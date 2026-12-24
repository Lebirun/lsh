#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <lsh/builtin.h>
#include <lsh/parser.h>
#include <lsh/shell.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"
#include "parser.h"
#include "shell/path.h"

static const char source_usage[] = "usage: . <path>\n";

int builtin_dot(struct mrsh_state *state, int argc, char *argv[]) {
	char *path;
	int fd;
	struct mrsh_parser *parser;
	struct mrsh_program *program;
	int ret;
	struct mrsh_position err_pos;
	const char *err_msg;

	if (argc != 2) {
		fprintf(stderr, source_usage);
		return 1;
	}

	path = expand_path(state, argv[1], false, false);
	if (!path) {
		fprintf(stderr, "%s: not found\n", argv[1]);
		if (!state->interactive) {
			state->exit = 1;
		}
		return 1;
	}

	fd = open(path, O_RDONLY | O_CLOEXEC);
	free(path);
	if (fd < 0) {
		fprintf(stderr, "unable to open %s for reading: %s\n",
			argv[1], strerror(errno));
		goto error;
	}

	parser = parser_with_script_fd(fd);
	if (parser == NULL) {
		close(fd);
		goto error;
	}
	program = mrsh_parse_program(parser);
	close(fd);

	err_msg = mrsh_parser_error(parser, &err_pos);
	if (err_msg != NULL) {
		fprintf(stderr, "%s %d:%d: %s\n",
			argv[1], err_pos.line, err_pos.column, err_msg);
		ret = 1;
	} else {
		ret = 0;
	}
	mrsh_parser_destroy(parser);

	if (ret == 0 && program != NULL) {
		ret = mrsh_run_program(state, program);
	}
	mrsh_program_destroy(program);
	return ret;

error:
	if (!state->interactive) {
		state->exit = 1;
	}
	return 1;
}
