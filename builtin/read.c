#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/buffer.h>
#include <lsh/shell.h>
#include <shell/word.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"
#include "mrsh_getopt.h"

static const char read_usage[] = "usage: read [-r] var...\n";

int builtin_read(struct mrsh_state *state, int argc, char *argv[]) {
	struct mrsh_buffer buf;
	struct mrsh_buffer buf_last;
	struct mrsh_array fields;
	struct mrsh_array strs;
	struct mrsh_word_string *ws;
	const char *ps2;
	char *field;
	ssize_t n_read;
	size_t i;
	unsigned char input;
	bool raw;
	bool escaped;
	bool eof;
	int opt;
	int c;

	raw = false;
	_mrsh_optind = 0;
	while ((opt = _mrsh_getopt(argc, argv, ":r")) != -1) {
		switch (opt) {
		case 'r':
			raw = true;
			break;
		default:
			fprintf(stderr, "read: unknown option -- %c\n", _mrsh_optopt);
			fprintf(stderr, read_usage);
			return 1;
		}
	}
	if (_mrsh_optind == argc) {
		fprintf(stderr, read_usage);
		return 1;
	}

	memset(&buf, 0, sizeof(buf));
	escaped = false;
	eof = false;
	c = 0;
	while (true) {
		n_read = read(STDIN_FILENO, &input, 1);
		if (n_read < 0 && errno == EINTR) {
			continue;
		}
		if (n_read <= 0) {
			eof = true;
			break;
		}
		c = input;
		if (!raw && !escaped && c == '\\') {
			escaped = true;
			continue;
		}
		if (c == '\n') {
			if (escaped) {
				escaped = false;
				ps2 = mrsh_env_get(state, "PS2", NULL);
				fprintf(stderr, "%s", ps2 != NULL ? ps2 : "> ");
				continue;
			}
			break;
		}
		escaped = false;
		mrsh_buffer_append_char(&buf, (char)c);
	}
	mrsh_buffer_append_char(&buf, '\0');

	memset(&fields, 0, sizeof(fields));
	ws = mrsh_word_string_create(mrsh_buffer_steal(&buf), false);
	split_fields(&fields, &ws->word, mrsh_env_get(state, "IFS", NULL));
	mrsh_word_destroy(&ws->word);

	memset(&strs, 0, sizeof(strs));
	get_fields_str(&strs, &fields);
	for (i = 0; i < fields.len; ++i) {
		mrsh_word_destroy(fields.data[i]);
	}
	mrsh_array_finish(&fields);
	fields = strs;

	if (fields.len <= (size_t)(argc - _mrsh_optind)) {
		for (i = 0; i < fields.len; ++i) {
			mrsh_env_set(state, argv[_mrsh_optind + i], (char *)fields.data[i], MRSH_VAR_ATTRIB_NONE);
		}
		for (i = fields.len; i < (size_t)(argc - _mrsh_optind); ++i) {
			mrsh_env_set(state, argv[_mrsh_optind + i], "", MRSH_VAR_ATTRIB_NONE);
		}
	} else {
		for (i = 0; i < (size_t)(argc - _mrsh_optind - 1); ++i) {
			mrsh_env_set(state, argv[_mrsh_optind + i], (char *)fields.data[i], MRSH_VAR_ATTRIB_NONE);
		}
		memset(&buf_last, 0, sizeof(buf_last));
		for (i = (size_t)(argc - _mrsh_optind - 1); i < fields.len; ++i) {
			field = (char *)fields.data[i];
			mrsh_buffer_append(&buf_last, field, strlen(field));
			if (i != fields.len - 1) {
				mrsh_buffer_append_char(&buf_last, ' ');
			}
		}
		mrsh_buffer_append_char(&buf_last, '\0');
		mrsh_env_set(state, argv[argc - 1], buf_last.data, MRSH_VAR_ATTRIB_NONE);
		mrsh_buffer_finish(&buf_last);
	}

	for (i = 0; i < fields.len; ++i) {
		free(fields.data[i]);
	}
	mrsh_array_finish(&fields);

	if (eof) {
		return 1;
	} else {
		return 0;
	}
}
