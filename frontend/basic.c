
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/buffer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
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
	struct mrsh_buffer buf;
	ssize_t n_read;
	size_t line_len;
	char c;

	(void)state;
	memset(&buf, 0, sizeof(buf));
	*line = NULL;
	fprintf(stderr, "%s", prompt);
	while (true) {
		n_read = read(STDIN_FILENO, &c, 1);
		if (n_read < 0 && errno == EINTR) {
			mrsh_buffer_finish(&buf);
			*line = strdup("\n");
			return *line != NULL ? 1 : 0;
		}
		if (n_read < 0) {
			perror("read");
			mrsh_buffer_finish(&buf);
			return 0;
		}
		if (n_read == 0) {
			if (buf.len == 0) {
				mrsh_buffer_finish(&buf);
				return 0;
			}
			break;
		}
		if (!mrsh_buffer_append_char(&buf, c)) {
			mrsh_buffer_finish(&buf);
			return 0;
		}
		if (c == '\n') {
			break;
		}
	}
	if (!mrsh_buffer_append_char(&buf, '\0')) {
		mrsh_buffer_finish(&buf);
		return 0;
	}
	line_len = buf.len - 1;
	*line = mrsh_buffer_steal(&buf);
	return line_len;
}
