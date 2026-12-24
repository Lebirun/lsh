#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <lsh/ast.h>
#include <lsh/buffer.h>
#include <lsh/builtin.h>
#include <lsh/entry.h>
#include <lsh/parser.h>
#include <lsh/shell.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "frontend.h"
#include "parser.h"

extern char **environ;

int __attribute__((section(".text.hot.user"))) main(int argc, char *argv[]) {
	struct mrsh_state *state;
	struct mrsh_init_args init_args;
	struct mrsh_buffer parser_buffer;
	struct mrsh_buffer read_buffer;
	struct mrsh_parser *parser;
	struct mrsh_program *prog;
	struct mrsh_position err_pos;
	const char *err_msg;
	char *prompt;
	size_t n;
	int fd;
	int exit_status;

	memset(&init_args, 0, sizeof(init_args));
	memset(&parser_buffer, 0, sizeof(parser_buffer));
	memset(&read_buffer, 0, sizeof(read_buffer));
	state = mrsh_state_create();
	if (state == NULL) {
		return 1;
	}
	if (mrsh_process_args(state, &init_args, argc, argv) != 0) {
		mrsh_state_destroy(state);
		return 1;
	}

	if (!mrsh_populate_env(state, environ)) {
		mrsh_state_destroy(state);
		return 1;
	}
	mrsh_env_set(state, "PATH", "/bin:/sbin:/usr/bin:/usr/sbin", MRSH_VAR_ATTRIB_EXPORT);
	if (!mrsh_env_get(state, "TERM", NULL)) {
		mrsh_env_set(state, "TERM", "linux", MRSH_VAR_ATTRIB_EXPORT);
	}

	fd = -1;
	if (state->interactive) {
		interactive_init(state);
		parser = mrsh_parser_with_buffer(&parser_buffer);
	} else {
		if (init_args.command_str) {
			parser = mrsh_parser_with_data(init_args.command_str,
				strlen(init_args.command_str));
		} else {
			if (init_args.command_file) {
				fd = open(init_args.command_file, O_RDONLY | O_CLOEXEC);
				if (fd < 0) {
					fprintf(stderr, "failed to open %s for reading: %s\n",
						init_args.command_file, strerror(errno));
					mrsh_state_destroy(state);
					return 1;
				}
				parser = parser_with_script_fd(fd);
			} else {
				fd = STDIN_FILENO;
				parser = mrsh_parser_with_fd(fd);
			}
		}
	}
	if (parser == NULL) {
		mrsh_state_destroy(state);
		if (fd >= 0) {
			close(fd);
		}
		return 1;
	}
	mrsh_state_set_parser_alias_func(state, parser);

	if (state->options & MRSH_OPT_MONITOR) {
		if (!mrsh_set_job_control(state, true)) {
			fprintf(stderr, "failed to enable job control\n");
		}
	}

	if (!(state->options & MRSH_OPT_NOEXEC)) {
		
		if (state->frame->argv[0][0] == '-') {
			mrsh_source_profile(state);
		}
		if (state->interactive) {
			mrsh_source_env(state);
		}
	}

	while (state->exit == -1) {
		if (state->interactive) {
			if (read_buffer.len > 0) {
				prompt = mrsh_get_ps2(state);
			} else {
				prompt = mrsh_get_ps1(state, 0);
			}
			n = interactive_next(state, &read_buffer, prompt);
			mrsh_prompt_free(prompt);
			if (n == 0) {
				state->exit = state->last_status;
				continue;
			}

			parser_buffer.len = 0;
			if (!mrsh_buffer_append(&parser_buffer,
					read_buffer.data, read_buffer.len)) {
				state->exit = 1;
				break;
			}

			mrsh_parser_reset(parser);
		}

		prog = mrsh_parse_line(parser);
		if (state->interactive && mrsh_parser_continuation_line(parser)) {
		} else if (prog == NULL) {
			err_msg = mrsh_parser_error(parser, &err_pos);
			if (err_msg != NULL) {
				mrsh_buffer_finish(&read_buffer);
				fprintf(stderr, "%s:%d:%d: syntax error: %s\n",
					state->frame->argv[0], err_pos.line, err_pos.column,
					err_msg);
				if (state->interactive) {
					continue;
				} else {
					state->exit = 1;
					break;
				}
			} else if (mrsh_parser_eof(parser)) {
				state->exit = state->last_status;
				break;
			} else {
				fprintf(stderr, "unknown error\n");
				state->exit = 1;
				break;
			}
		} else {
			if ((state->options & MRSH_OPT_NOEXEC)) {
				mrsh_program_print(prog);
			} else {
				mrsh_run_program(state, prog);
				mrsh_destroy_terminated_jobs(state);
			}
			mrsh_buffer_finish(&read_buffer);
		}
		mrsh_program_destroy(prog);
	}

	if (state->interactive) {
		printf("\n");
	}

	exit_status = state->exit;

	mrsh_run_exit_trap(state);

	mrsh_buffer_finish(&read_buffer);
	mrsh_parser_destroy(parser);
	mrsh_buffer_finish(&parser_buffer);
	mrsh_state_destroy(state);
	if (fd >= 0) {
		close(fd);
	}

	return exit_status;
}
