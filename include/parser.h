#ifndef PARSER_H
#define PARSER_H

#include <stdio.h>
#include <lsh/buffer.h>
#include <lsh/parser.h>

enum symbol_name {
	EOF_TOKEN,
	TOKEN,

	NEWLINE,

	
	

	AND_IF,
	OR_IF,
	DSEMI,

	DLESS,
	DGREAT,
	LESSAND,
	GREATAND,
	LESSGREAT,
	DLESSDASH,

	CLOBBER,
};

struct symbol {
	enum symbol_name name;
	char *str;
};

extern const struct symbol operators[];
extern const size_t operators_len;
extern const size_t operators_max_str_len;

extern const char *const keywords[];
extern const size_t keywords_len;

struct lsh_parser {
	int fd;
	unsigned int read_ahead;
	struct lsh_buffer *in_buf;
	bool eof;

	struct lsh_buffer buf;
	size_t buf_start;
	struct lsh_position pos;

	struct {
		char *msg;
		struct lsh_position pos;
	} error;

	bool has_sym;
	enum symbol_name sym;

	struct lsh_array here_documents;
	bool continuation_line;

	lsh_parser_alias_func alias;
	void *alias_user_data;

	int arith_nested_parens;
};

static inline const char *parser_data(const struct lsh_parser *parser) {
	return parser->buf.data + parser->buf_start;
}

typedef struct lsh_word *(*word_func)(struct lsh_parser *parser, char end);

struct lsh_parser *parser_with_script_fd(int fd);
size_t parser_peek(struct lsh_parser *parser, char *buf, size_t size);
char parser_peek_char(struct lsh_parser *parser);
size_t parser_read(struct lsh_parser *parser, char *buf, size_t size);
char parser_read_char(struct lsh_parser *parser);
bool token(struct lsh_parser *parser, const char *str,
	struct lsh_range *range);
bool expect_token(struct lsh_parser *parser, const char *str,
	struct lsh_range *range);
char *read_token(struct lsh_parser *parser, size_t len,
	struct lsh_range *range);
void read_continuation_line(struct lsh_parser *parser);
void parser_set_error(struct lsh_parser *parser, const char *msg);
void parser_begin(struct lsh_parser *parser);
bool is_operator_start(char c);
enum symbol_name get_symbol(struct lsh_parser *parser);

void consume_symbol(struct lsh_parser *parser);
bool symbol(struct lsh_parser *parser, enum symbol_name sym);
bool eof(struct lsh_parser *parser);
bool newline(struct lsh_parser *parser);
void linebreak(struct lsh_parser *parser);
bool newline_list(struct lsh_parser *parser);

size_t peek_name(struct lsh_parser *parser, bool in_braces);
size_t peek_word(struct lsh_parser *parser, char end);
struct lsh_word *expect_dollar(struct lsh_parser *parser);
struct lsh_word *back_quotes(struct lsh_parser *parser);
struct lsh_word *word(struct lsh_parser *parser, char end);
struct lsh_word *arithmetic_word(struct lsh_parser *parser, char end);
struct lsh_word *parameter_expansion_word(struct lsh_parser *parser);

#endif
