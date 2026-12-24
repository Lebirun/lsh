#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/array.h>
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

static struct mrsh_array basic_history
	__attribute__((section(".bss.hot.user")));
static size_t basic_history_start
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

static void basic_move(size_t count, char direction) {
	char sequence[32];
	int length;

	if (count == 0) return;
	length = snprintf(sequence, sizeof(sequence), "\033[%lu%c",
		(unsigned long)count, direction);
	if (length > 0) basic_write(sequence, (size_t)length);
}

static void basic_redraw(const char *prompt, const char *line,
		size_t length, size_t cursor) {
	basic_puts("\r\033[2K");
	basic_puts(prompt);
	basic_write(line, length);
	if (cursor < length) basic_move(length - cursor, 'D');
}

static void basic_add_history(const char *line, size_t length) {
	const char *last;
	char *entry;

	if (length == 0) return;
	if (basic_history.len > 0) {
		last = basic_history.data[(basic_history_start + basic_history.len - 1)
			% BASIC_HISTORY_COUNT];
		if (strlen(last) == length && memcmp(last, line, length) == 0)
			return;
	}
	entry = malloc(length + 1);
	if (entry == NULL) return;
	memcpy(entry, line, length);
	entry[length] = '\0';
	if (basic_history.len == BASIC_HISTORY_COUNT) {
		free(basic_history.data[basic_history_start]);
		basic_history.data[basic_history_start] = entry;
		basic_history_start = (basic_history_start + 1) % BASIC_HISTORY_COUNT;
	} else if (mrsh_array_add(&basic_history, entry) < 0) {
		free(entry);
	}
}

enum basic_key {
	KEY_UP = 256,
	KEY_DOWN,
	KEY_RIGHT,
	KEY_LEFT,
	KEY_HOME,
	KEY_END,
	KEY_DELETE,
};

static int basic_read_escape(void) {
	char first;
	char second;
	char third;

	if (read(STDIN_FILENO, &first, 1) != 1) return 27;
	if (first != '[' && first != 'O') return 27;
	if (read(STDIN_FILENO, &second, 1) != 1) return 27;
	if (second == 'A') return KEY_UP;
	if (second == 'B') return KEY_DOWN;
	if (second == 'C') return KEY_RIGHT;
	if (second == 'D') return KEY_LEFT;
	if (second == 'H') return KEY_HOME;
	if (second == 'F') return KEY_END;
	if (first == '[' && second >= '0' && second <= '9') {
		if (read(STDIN_FILENO, &third, 1) != 1) return 27;
		if (third == '~') {
			if (second == '1' || second == '7') return KEY_HOME;
			if (second == '3') return KEY_DELETE;
			if (second == '4' || second == '8') return KEY_END;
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
	size_t start;
	size_t end;
	size_t result = 0;
	size_t history_index;
	int key;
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
	history_index = basic_history.len;
	basic_puts(prompt);
	for (;;) {
		n_read = read(STDIN_FILENO, &c, 1);
		if (n_read <= 0) {
			if (n_read < 0 && errno == EINTR) continue;
			break;
		}
		key = (unsigned char)c;
		switch (key) {
		case 27: key = basic_read_escape(); break;
		case 1: key = KEY_HOME; break;
		case 2: key = KEY_LEFT; break;
		case 5: key = KEY_END; break;
		case 6: key = KEY_RIGHT; break;
		case 14: key = KEY_DOWN; break;
		case 16: key = KEY_UP; break;
		}
		if (key == '\r' || key == '\n' || key == 3) {
			if (key == 3) {
				basic_puts("^C\r\n");
				buffer->len = initial_len;
			} else {
				basic_puts("\r\n");
				if (initial_len == 0 && length > 0)
					basic_add_history(buffer->data, length);
			}
			if (mrsh_buffer_append_char(buffer, '\n'))
				result = buffer->len - initial_len;
			break;
		}
		if (key == 4 && length == 0) break;
		if (key == 12) {
			basic_puts("\033[H\033[2J");
			basic_redraw(prompt, basic_line(buffer, initial_len), length,
				cursor);
			continue;
		}
		if (key == KEY_UP || key == KEY_DOWN) {
			if (key == KEY_UP) {
				if (history_index > 0) history_index--;
			} else if (history_index < basic_history.len) {
				history_index++;
			}
			buffer->len = initial_len;
			length = 0;
			if (history_index < basic_history.len) {
				position = basic_history.data[(basic_history_start + history_index)
					% BASIC_HISTORY_COUNT];
				length = strlen(position);
				if (!mrsh_buffer_append(buffer, position, length)) break;
			}
			cursor = length;
			basic_redraw(prompt, basic_line(buffer, initial_len), length,
				cursor);
			continue;
		}
		if (key == KEY_RIGHT) {
			if (cursor < length) {
				basic_move(1, 'C');
				cursor++;
			}
			continue;
		}
		if (key == KEY_LEFT) {
			if (cursor > 0) {
				basic_move(1, 'D');
				cursor--;
			}
			continue;
		}
		if (key == KEY_HOME) {
			basic_move(cursor, 'D');
			cursor = 0;
			continue;
		}
		if (key == KEY_END) {
			basic_move(length - cursor, 'C');
			cursor = length;
			continue;
		}
		start = end = cursor;
		switch (key) {
		case 127:
		case '\b':
			if (cursor > 0) start--;
			break;
		case 4:
		case KEY_DELETE:
			if (cursor < length) end++;
			break;
		case 11:
			end = length;
			break;
		case 21:
			start = 0;
			break;
		}
		if (start < end) {
			position = buffer->data + initial_len;
			memmove(position + start, position + end, length - end);
			buffer->len -= end - start;
			length -= end - start;
			cursor = start;
			basic_redraw(prompt, position, length, cursor);
			continue;
		}
		if (key < 32 || key >= 127) continue;
		if (mrsh_buffer_reserve(buffer, 1) == NULL) break;
		position = buffer->data + initial_len;
		tail = length - cursor;
		memmove(position + cursor + 1, position + cursor, tail);
		position[cursor] = (char)key;
		buffer->len++;
		length++;
		cursor++;
		basic_write(position + cursor - 1, tail + 1);
		basic_move(tail, 'D');
	}
	tcsetattr(STDIN_FILENO, TCSANOW, &saved);
	return result;
}
