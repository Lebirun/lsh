#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <lsh/buffer.h>
#include <lsh/builtin.h>
#include <lsh/parser.h>
#include <lsh/shell.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"

static const char eval_usage[] = "usage: eval [cmds...]\n";

int builtin_eval(struct lsh_state *state, int argc, char *argv[]) {
	struct lsh_buffer buf = {0};
	struct lsh_parser *parser;
	struct lsh_program *program = NULL;
	struct lsh_position err_pos;
	const char *err_msg;
	int ret = 1;
	int i;

	if (argc == 1) {
		fprintf(stderr, eval_usage);
		return 1;
	}

	for (i = 1; i < argc; ++i) {
		if (!lsh_buffer_append(&buf, argv[i], strlen(argv[i])) ||
				!lsh_buffer_append_char(&buf, i + 1 == argc ? '\n' : ' ')) {
			goto finish;
		}
	}

	parser = lsh_parser_with_buffer(&buf);
	if (parser == NULL) {
		goto finish;
	}
	program = lsh_parse_program(parser);
	err_msg = lsh_parser_error(parser, &err_pos);
	if (err_msg != NULL) {
		fprintf(stderr, "%s %d:%d: %s\n",
			argv[1], err_pos.line, err_pos.column, err_msg);
	} else {
		ret = 0;
	}

	lsh_parser_destroy(parser);
finish:
	lsh_buffer_finish(&buf);
	if (ret == 0 && program != NULL) {
		ret = lsh_run_program(state, program);
	}
	lsh_program_destroy(program);
	return ret;
}
