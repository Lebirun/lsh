#include <errno.h>
#include <lsh/builtin.h>
#include <lsh/shell.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"

static const char shift_usage[] = "usage: shift [n]\n";

int builtin_shift(struct mrsh_state *state, int argc, char *argv[]) {
	struct mrsh_call_frame *frame = state->frame;
	long n = 1;
	char *endptr;
	int i;

	if (argc > 2) {
		fprintf(stderr, shift_usage);
		return 1;
	}
	if (argc == 2) {
		errno = 0;
		n = strtol(argv[1], &endptr, 10);
		if (endptr == argv[1] || *endptr != '\0' || errno != 0) {
			fprintf(stderr, shift_usage);
			if (!state->interactive) {
				state->exit = 1;
			}
			return 1;
		}
	}
	if (n == 0) {
		return 0;
	} else if (n < 1) {
		fprintf(stderr, "shift: [n] must be positive\n");
		if (!state->interactive) {
			state->exit = 1;
		}
		return 1;
	} else if (n > frame->argc - 1) {
		fprintf(stderr, "shift: [n] must be less than $#\n");
		if (!state->interactive) {
			state->exit = 1;
		}
		return 1;
	}
	for (i = 1; i <= n; ++i) {
		free(frame->argv[i]);
	}
	frame->argc -= n;
	memmove(frame->argv + 1, frame->argv + 1 + n,
		frame->argc * sizeof(*frame->argv));
	return 0;
}
