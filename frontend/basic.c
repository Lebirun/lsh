
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <lsh/shell.h>
#include <lsh/parser.h>
#include "frontend.h"

void interactive_init(struct mrsh_state *state) {
	struct sigaction sa;

	(void)state;
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigaction(SIGINT, &sa, NULL);
}

size_t interactive_next(struct mrsh_state *state,
		char **line, const char *prompt) {
	size_t len = 0;
	char *_line = NULL;
	ssize_t n_read;

	(void)state;
	fprintf(stderr, "%s", prompt);
	errno = 0;
	n_read = getline(&_line, &len, stdin);
	if (n_read < 0) {
		free(_line);
		if (errno == EINTR) {
			*line = strdup("\n");
			return *line ? 1 : 0;
		}
		if (errno != 0) {
			perror("getline");
		}
		return 0;
	}
	*line = _line;
	return n_read;
}
