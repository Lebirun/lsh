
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

size_t __attribute__((section(".text.hot.user"))) interactive_next(struct mrsh_state *state,
		struct mrsh_buffer *buffer, const char *prompt) {
	ssize_t n_read;
	size_t initial_len;
	size_t prompt_len;
	char c;

	(void)state;
	initial_len = buffer->len;
	prompt_len = 0;
	while (prompt[prompt_len] != '\0') {
		prompt_len++;
	}
	write(STDERR_FILENO, prompt, prompt_len);
	while (true) {
		n_read = read(STDIN_FILENO, &c, 1);
		if (n_read < 0 && errno == EINTR) {
			if (!mrsh_buffer_append_char(buffer, '\n')) {
				return 0;
			}
			return 1;
		}
		if (n_read < 0) {
			perror("read");
			return 0;
		}
		if (n_read == 0) {
			if (buffer->len == initial_len) {
				return 0;
			}
			break;
		}
		if (!mrsh_buffer_append_char(buffer, c)) {
			return 0;
		}
		if (c == '\n') {
			break;
		}
	}
	return buffer->len - initial_len;
}
