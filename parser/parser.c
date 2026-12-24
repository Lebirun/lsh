#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <lsh/buffer.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "ast.h"
#include "parser.h"

#define SCRIPT_READ_SIZE 4096

const struct symbol operators[] = {
	{ DLESSDASH, "<<-" },
	{ AND_IF, "&&" },
	{ OR_IF, "||" },
	{ DSEMI, ";;" },
	{ DLESS, "<<" },
	{ DGREAT, ">>" },
	{ LESSAND, "<&" },
	{ GREATAND, ">&" },
	{ LESSGREAT, "<>" },
	{ CLOBBER, ">|" },
};

const size_t operators_len = sizeof(operators) / sizeof(operators[0]);
const size_t operators_max_str_len = 3;

const char *const keywords[] = {
	"if",
	"then",
	"else",
	"elif",
	"fi",
	"do",
	"done",

	"case",
	"esac",
	"while",
	"until",
	"for",

	"{",
	"}",
	"!",
	"in",
};

const size_t keywords_len = sizeof(keywords) / sizeof(keywords[0]);

static struct mrsh_parser *parser_create(void) {
	struct mrsh_parser *parser;

	parser = calloc(1, sizeof(*parser));
	if (parser != NULL) {
		parser->fd = -1;
		parser->pos.line = parser->pos.column = 1;
	}
	return parser;
}

struct mrsh_parser *mrsh_parser_with_fd(int fd) {
	struct mrsh_parser *parser = parser_create();

	if (parser != NULL) {
		parser->fd = fd;
	}
	return parser;
}

struct mrsh_parser *parser_with_script_fd(int fd) {
	struct mrsh_parser *parser = mrsh_parser_with_fd(fd);
	struct stat st;

	if (parser != NULL && fd != STDIN_FILENO && fstat(fd, &st) == 0 &&
			S_ISREG(st.st_mode) && st.st_size > 0) {
		parser->read_ahead = st.st_size < SCRIPT_READ_SIZE ?
			(unsigned int)st.st_size + 1 : SCRIPT_READ_SIZE;
	}
	return parser;
}

struct mrsh_parser *mrsh_parser_with_data(const char *buf, size_t len) {
	struct mrsh_parser *parser;
	char *data;

	if (len == SIZE_MAX) {
		return NULL;
	}
	parser = parser_create();
	if (parser == NULL) {
		return NULL;
	}
	data = mrsh_buffer_add(&parser->buf, len + 1);
	if (data == NULL) {
		free(parser);
		return NULL;
	}
	if (len > 0) {
		memcpy(data, buf, len);
	}
	data[len] = '\0';
	parser->eof = true;
	return parser;
}

struct mrsh_parser *mrsh_parser_with_buffer(struct mrsh_buffer *buf) {
	struct mrsh_parser *parser = parser_create();

	if (parser != NULL) {
		parser->in_buf = buf;
	}
	return parser;
}

void mrsh_parser_destroy(struct mrsh_parser *parser) {
	if (parser == NULL) {
		return;
	}
	mrsh_buffer_finish(&parser->buf);
	mrsh_array_finish(&parser->here_documents);
	free(parser->error.msg);
	free(parser);
}

static ssize_t parser_peek_fd(struct mrsh_parser *parser, size_t size) {
	char *dst;
	ssize_t n;
	size_t n_read;
	size_t read_size;
	size_t space;

	assert(parser->fd >= 0);

	n_read = 0;
	while (n_read < size) {
		read_size = size - n_read;
		if (read_size < parser->read_ahead) {
			space = parser->buf.cap - parser->buf.len;
			read_size = space >= read_size && space < parser->read_ahead ?
				space : parser->read_ahead;
		}
		dst = mrsh_buffer_reserve(&parser->buf, read_size);
		if (dst == NULL) {
			return -1;
		}

		errno = 0;
		n = read(parser->fd, dst, read_size);
		if (n < 0 && errno == EINTR) {
			continue;
		} else if (n < 0) {
			return -1;
		} else if (n == 0) {
			break;
		}

		parser->buf.len += n;
		n_read += n;
	}

	return n_read;
}

static ssize_t parser_peek_buffer(struct mrsh_parser *parser, size_t size) {
	struct mrsh_buffer previous;
	size_t n_read;

	assert(parser->in_buf != NULL);

	n_read = parser->in_buf->len;
	if (n_read == 0) {
		return 0;
	}

	if (parser->buf.len == 0) {
		previous = parser->buf;
		parser->buf = *parser->in_buf;
		*parser->in_buf = previous;
		parser->in_buf->len = 0;
		return n_read;
	}
	if (n_read > size) {
		n_read = size;
	}

	if (!mrsh_buffer_append(&parser->buf, parser->in_buf->data, n_read)) {
		return -1;
	}
	memmove(parser->in_buf->data, parser->in_buf->data + n_read,
		parser->in_buf->len - n_read);
	parser->in_buf->len -= n_read;

	return n_read;
}

size_t parser_peek(struct mrsh_parser *parser, char *buf, size_t size) {
	size_t available = parser->buf.len - parser->buf_start;
	size_t n_more;
	ssize_t n_read;

	if (size > available && !parser->eof) {
		if (parser->buf_start > 0 && (parser->read_ahead > 0 ||
				size >= parser->buf.cap - parser->buf_start)) {
			memmove(parser->buf.data, parser_data(parser), available);
			parser->buf.len = available;
			parser->buf_start = 0;
		}

		n_more = size - available;
		if (parser->fd >= 0) {
			n_read = parser_peek_fd(parser, n_more);
		} else if (parser->in_buf != NULL) {
			n_read = parser_peek_buffer(parser, n_more);
		} else {
			n_read = 0;
		}
		if (n_read < 0 || ((size_t)n_read < n_more &&
				!mrsh_buffer_append_char(&parser->buf, '\0'))) {
			parser_set_error(parser, "failed to read");
			return 0;
		}
		parser->eof = (size_t)n_read < n_more;
		available = parser->buf.len - parser->buf_start;
	}

	if (size > available) {
		size = available;
	}
	if (buf != NULL && size > 0) {
		memcpy(buf, parser_data(parser), size);
	}
	return size;
}

char parser_peek_char(struct mrsh_parser *parser) {
	char c = '\0';
	parser_peek(parser, &c, sizeof(char));
	return c;
}

size_t parser_read(struct mrsh_parser *parser, char *buf, size_t size) {
	size_t n = parser_peek(parser, buf, size);
	const char *data;
	size_t i;

	if (n > 0) {
		data = parser_data(parser);
		for (i = 0; i < n; ++i) {
			assert(data[i] != '\0');
			++parser->pos.offset;
			if (data[i] == '\n') {
				++parser->pos.line;
				parser->pos.column = 1;
			} else {
				++parser->pos.column;
			}
		}

		parser->buf_start += n;
		if (parser->buf_start == parser->buf.len) {
			parser->buf_start = parser->buf.len = 0;
		}
		parser->continuation_line = false;
	}
	return n;
}

char parser_read_char(struct mrsh_parser *parser) {
	char c = '\0';
	parser_read(parser, &c, sizeof(char));
	return c;
}

void read_continuation_line(struct mrsh_parser *parser) {
	char c = parser_read_char(parser);
	assert(c == '\n');
	parser->continuation_line = true;
}

bool is_operator_start(char c) {
	switch (c) {
	case '&':
	case '|':
	case ';':
	case '<':
	case '>':
		return true;
	default:
		return false;
	}
}

void parser_set_error(struct mrsh_parser *parser, const char *msg) {
	if (msg != NULL) {
		if (parser->error.msg != NULL) {
			return;
		}

		parser->here_documents.len = 0;
		parser->error.pos = parser->pos;
		parser->error.msg = strdup(msg);
	} else {
		free(parser->error.msg);

		parser->error.pos = (struct mrsh_position){0};
		parser->error.msg = NULL;
	}
}

const char *mrsh_parser_error(struct mrsh_parser *parser,
		struct mrsh_position *pos) {
	if (pos != NULL) {
		*pos = parser->error.pos;
	}
	return parser->error.msg;
}

void parser_begin(struct mrsh_parser *parser) {
	parser_set_error(parser, NULL);
	parser->continuation_line = false;
}


static void next_symbol(struct mrsh_parser *parser) {
	char c;
	const char *str;
	size_t i;
	size_t j;

	parser->has_sym = true;
	c = parser_peek_char(parser);
	while (isblank((unsigned char)c)) {
		parser_read_char(parser);
		c = parser_peek_char(parser);
	}
	if (c == '#') {
		do {
			parser_read_char(parser);
			c = parser_peek_char(parser);
		} while (c != '\0' && c != '\n');
	}

	if (c == '\0') {
		parser->sym = EOF_TOKEN;
		return;
	}
	if (c == '\n') {
		parser->sym = NEWLINE;
		return;
	}

	if (is_operator_start(c)) {
		for (i = 0; i < operators_len; ++i) {
			str = operators[i].str;
			for (j = 0; str[j] != '\0'; ++j) {
				if (parser_peek(parser, NULL, j + 1) != j + 1 ||
						parser_data(parser)[j] != str[j]) {
					break;
				}
			}
			if (str[j] == '\0') {
				parser->sym = operators[i].name;
				return;
			}
		}
	}

	parser->sym = TOKEN;
}

enum symbol_name get_symbol(struct mrsh_parser *parser) {
	if (!parser->has_sym) {
		next_symbol(parser);
	}
	return parser->sym;
}

void consume_symbol(struct mrsh_parser *parser) {
	parser->has_sym = false;
}

bool symbol(struct mrsh_parser *parser, enum symbol_name sym) {
	return get_symbol(parser) == sym;
}

bool eof(struct mrsh_parser *parser) {
	return symbol(parser, EOF_TOKEN);
}

bool newline(struct mrsh_parser *parser) {
	if (!symbol(parser, NEWLINE)) {
		return false;
	}
	char c = parser_read_char(parser);
	assert(c == '\n');
	consume_symbol(parser);
	return true;
}

void linebreak(struct mrsh_parser *parser) {
	while (newline(parser)) {
		
	}
}

bool newline_list(struct mrsh_parser *parser) {
	if (!newline(parser)) {
		return false;
	}

	linebreak(parser);
	return true;
}

bool mrsh_parser_eof(struct mrsh_parser *parser) {
	return parser->has_sym && parser->sym == EOF_TOKEN;
}

void mrsh_parser_set_alias_func(struct mrsh_parser *parser,
		mrsh_parser_alias_func alias, void *user_data) {
	parser->alias = alias;
	parser->alias_user_data = user_data;
}

bool mrsh_parser_continuation_line(struct mrsh_parser *parser) {
	return parser->continuation_line;
}

void mrsh_parser_reset(struct mrsh_parser *parser) {
	parser->buf_start = parser->buf.len = 0;
	parser->eof = false;
	parser->has_sym = false;
	parser->pos = (struct mrsh_position){0};
}
