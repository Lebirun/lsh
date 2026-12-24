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

int builtin_eval(struct mrsh_state *state, int argc, char *argv[]) {
	struct mrsh_buffer buf = {0};
	struct mrsh_parser *parser;
	struct mrsh_program *program = NULL;
	struct mrsh_position err_pos;
	const char *err_msg;
	int ret = 1;
	int i;

	if (argc == 1) {
		fprintf(stderr, eval_usage);
		return 1;
	}

	for (i = 1; i < argc; ++i) {
		if (!mrsh_buffer_append(&buf, argv[i], strlen(argv[i])) ||
				!mrsh_buffer_append_char(&buf, i + 1 == argc ? '\n' : ' ')) {
			goto finish;
		}
	}

	parser = mrsh_parser_with_buffer(&buf);
	if (parser == NULL) {
		goto finish;
	}
	program = mrsh_parse_program(parser);
	err_msg = mrsh_parser_error(parser, &err_pos);
	if (err_msg != NULL) {
		fprintf(stderr, "%s %d:%d: %s\n",
			argv[1], err_pos.line, err_pos.column, err_msg);
	} else {
		ret = 0;
	}

	mrsh_parser_destroy(parser);
finish:
	mrsh_buffer_finish(&buf);
	if (ret == 0 && program != NULL) {
		ret = mrsh_run_program(state, program);
	}
	mrsh_program_destroy(program);
	return ret;
}
