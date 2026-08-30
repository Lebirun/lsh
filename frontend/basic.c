#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/buffer.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <termios.h>
#include <unistd.h>
#include <lsh/shell.h>
#include <lsh/parser.h>
#include "frontend.h"

#define BASIC_HISTORY_COUNT 32

static char *basic_history[BASIC_HISTORY_COUNT]
	__attribute__((section(".bss.hot.user")));
static int basic_history_count
	__attribute__((section(".bss.hot.user")));

static void basic_write(const char *text, size_t length) {
	ssize_t written;

	while (length > 0) {
		written = write(STDERR_FILENO, text, length);
		if (written <= 0) return;
		text += written;
		length -= (size_t)written;
	}
}

static void basic_puts(const char *text) {
	basic_write(text, strlen(text));
}

static const char *basic_line(const struct mrsh_buffer *buffer,
		size_t initial_len) {
	if (buffer->data == NULL) return "";
	return buffer->data + initial_len;
}

static void basic_move_left(size_t count) {
	char sequence[32];
	int length;

	if (count == 0) return;
	length = snprintf(sequence, sizeof(sequence), "\033[%luD",
		(unsigned long)count);
	if (length > 0) basic_write(sequence, (size_t)length);
}

static void basic_move_right(size_t count) {
	char sequence[32];
	int length;

	if (count == 0) return;
	length = snprintf(sequence, sizeof(sequence), "\033[%luC",
		(unsigned long)count);
	if (length > 0) basic_write(sequence, (size_t)length);
}

static void basic_redraw(const char *prompt, const char *line,
		size_t length, size_t cursor) {
	basic_puts("\r\033[2K");
	basic_puts(prompt);
	basic_write(line, length);
	if (cursor < length) basic_move_left(length - cursor);
}

static void basic_add_history(const char *line, size_t length) {
	char *entry;
	int i;

	if (length == 0) return;
	if (basic_history_count > 0 &&
		strlen(basic_history[basic_history_count - 1]) == length &&
		memcmp(basic_history[basic_history_count - 1], line, length) == 0)
		return;
	entry = malloc(length + 1);
	if (entry == NULL) return;
	memcpy(entry, line, length);
	entry[length] = '\0';
	if (basic_history_count == BASIC_HISTORY_COUNT) {
		free(basic_history[0]);
		for (i = 1; i < BASIC_HISTORY_COUNT; i++)
			basic_history[i - 1] = basic_history[i];
		basic_history_count--;
	}
	basic_history[basic_history_count++] = entry;
}

static int basic_replace_line(struct mrsh_buffer *buffer, size_t initial_len,
		const char *line, size_t length) {
	buffer->len = initial_len;
	if (length == 0) return 1;
	return mrsh_buffer_append(buffer, line, length) ? 1 : 0;
}

static int basic_read_escape(void) {
	char first;
	char second;
	char third;

	if (read(STDIN_FILENO, &first, 1) != 1) return 27;
	if (first != '[' && first != 'O') return 27;
	if (read(STDIN_FILENO, &second, 1) != 1) return 27;
	if (second == 'A') return 1000;
	if (second == 'B') return 1001;
	if (second == 'C') return 1002;
	if (second == 'D') return 1003;
	if (second == 'H') return 1004;
	if (second == 'F') return 1005;
	if (first == '[' && second >= '0' && second <= '9') {
		if (read(STDIN_FILENO, &third, 1) != 1) return 27;
		if (third == '~') {
			if (second == '1' || second == '7') return 1004;
			if (second == '3') return 1006;
			if (second == '4' || second == '8') return 1005;
		}
	}
	return 27;
}

static size_t basic_canonical_next(struct mrsh_buffer *buffer,
		const char *prompt) {
	ssize_t n_read;
	size_t initial_len;
	char c;

	initial_len = buffer->len;
	basic_puts(prompt);
	for (;;) {
		n_read = read(STDIN_FILENO, &c, 1);
		if (n_read < 0 && errno == EINTR) {
			if (!mrsh_buffer_append_char(buffer, '\n')) return 0;
			return 1;
		}
		if (n_read < 0) {
			perror("read");
			return 0;
		}
		if (n_read == 0) {
			if (buffer->len == initial_len) return 0;
			break;
		}
		if (!mrsh_buffer_append_char(buffer, c)) return 0;
		if (c == '\n') break;
	}
	return buffer->len - initial_len;
}

void interactive_init(struct mrsh_state *state) {
	struct sigaction action;

	(void)state;
	memset(&action, 0, sizeof(action));
	action.sa_handler = SIG_IGN;
	sigaction(SIGINT, &action, NULL);
}

size_t __attribute__((section(".text.hot.user"))) interactive_next(
		struct mrsh_state *state, struct mrsh_buffer *buffer,
		const char *prompt) {
	struct termios saved;
	struct termios raw;
	ssize_t n_read;
	size_t initial_len;
	size_t length;
	size_t cursor;
	size_t tail;
	int key;
	int history_index;
	char c;
	char *position;

	(void)state;
	if (tcgetattr(STDIN_FILENO, &saved) != 0)
		return basic_canonical_next(buffer, prompt);
	raw = saved;
	raw.c_iflag &= ~(ICRNL | IXON);
	raw.c_lflag &= ~(ECHO | ICANON | ISIG | IEXTEN);
	raw.c_cc[VMIN] = 1;
	raw.c_cc[VTIME] = 0;
	if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0)
		return basic_canonical_next(buffer, prompt);

	initial_len = buffer->len;
	length = 0;
	cursor = 0;
	history_index = basic_history_count;
	basic_puts(prompt);
	for (;;) {
		n_read = read(STDIN_FILENO, &c, 1);
		if (n_read <= 0) {
			if (n_read < 0 && errno == EINTR) continue;
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return 0;
		}
		key = (unsigned char)c;
		if (key == 27) key = basic_read_escape();
		if (key == '\r' || key == '\n') {
			basic_puts("\r\n");
			if (initial_len == 0 && length > 0)
				basic_add_history(basic_line(buffer, initial_len), length);
			if (!mrsh_buffer_append_char(buffer, '\n')) {
				tcsetattr(STDIN_FILENO, TCSANOW, &saved);
				return 0;
			}
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return buffer->len - initial_len;
		}
		if (key == 4 && length == 0) {
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return 0;
		}
		if (key == 3) {
			basic_puts("^C\r\n");
			buffer->len = initial_len;
			if (!mrsh_buffer_append_char(buffer, '\n')) {
				tcsetattr(STDIN_FILENO, TCSANOW, &saved);
				return 0;
			}
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return 1;
		}
		if (key == 12) {
			basic_puts("\033[H\033[2J");
			basic_redraw(prompt, basic_line(buffer, initial_len), length,
				cursor);
			continue;
		}
		if (key == 127 || key == '\b') {
			if (cursor > 0) {
				position = buffer->data + initial_len;
				memmove(position + cursor - 1, position + cursor,
					length - cursor);
				buffer->len--;
				length--;
				cursor--;
				basic_redraw(prompt, position, length, cursor);
			}
			continue;
		}
		if (key == 1000 || key == 1001) {
			if (key == 1000 && history_index > 0) history_index--;
			if (key == 1001 && history_index < basic_history_count)
				history_index++;
			if (history_index < basic_history_count) {
				length = strlen(basic_history[history_index]);
				if (!basic_replace_line(buffer, initial_len,
						basic_history[history_index], length)) {
					tcsetattr(STDIN_FILENO, TCSANOW, &saved);
					return 0;
				}
			} else {
				length = 0;
				buffer->len = initial_len;
			}
			cursor = length;
			basic_redraw(prompt, basic_line(buffer, initial_len), length,
				cursor);
			continue;
		}
		if (key == 1002) {
			if (cursor < length) {
				basic_move_right(1);
				cursor++;
			}
			continue;
		}
		if (key == 1003) {
			if (cursor > 0) {
				basic_move_left(1);
				cursor--;
			}
			continue;
		}
		if (key == 1004) {
			basic_move_left(cursor);
			cursor = 0;
			continue;
		}
		if (key == 1005) {
			basic_move_right(length - cursor);
			cursor = length;
			continue;
		}
		if (key == 1006 || key == 4) {
			if (cursor < length) {
				position = buffer->data + initial_len;
				memmove(position + cursor, position + cursor + 1,
					length - cursor - 1);
				buffer->len--;
				length--;
				basic_redraw(prompt, position, length, cursor);
			}
			continue;
		}
		if (key < 32 || key > 126) continue;
		if (mrsh_buffer_reserve(buffer, 1) == NULL) {
			tcsetattr(STDIN_FILENO, TCSANOW, &saved);
			return 0;
		}
		position = buffer->data + initial_len;
		tail = length - cursor;
		memmove(position + cursor + 1, position + cursor, tail);
		position[cursor] = (char)key;
		buffer->len++;
		length++;
		cursor++;
		basic_write(position + cursor - 1, tail + 1);
		basic_move_left(tail);
	}
}
