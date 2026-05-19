#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/buffer.h>
#include <lsh/shell.h>
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "shell/path.h"

char *expand_path(struct mrsh_state *state, const char *file, bool exec,
		bool default_path) {
	const char *_pathe;
	char pathe_buf[512];
	char candidate[512];
	const char *start;
	const char *end;
	size_t dir_len;
	size_t file_len;
	size_t total_len;
	size_t pathe_size;
	bool slash;

	if (strchr(file, '/')) {
		return strdup(file);
	}

	_pathe = NULL;
	if (!default_path) {
		_pathe = mrsh_env_get(state, "PATH", NULL);
		if (!_pathe) {
			return NULL;
		}
	} else {
		pathe_size = confstr(_CS_PATH, NULL, 0);
		if (pathe_size == 0) {
			return NULL;
		}
		if (pathe_size > sizeof(pathe_buf)) {
			return NULL;
		}
		if (confstr(_CS_PATH, pathe_buf, pathe_size) != pathe_size) {
			return NULL;
		}
		_pathe = pathe_buf;
	}

	file_len = strlen(file);
	start = _pathe;
	while (start && *start) {
		end = start;
		while (*end && *end != ':')
			end++;
		dir_len = (size_t)(end - start);
		if (dir_len == 0) {
			goto next;
		}
		slash = start[dir_len - 1] == '/';
		total_len = dir_len + (slash ? 0 : 1) + file_len;
		if (total_len >= sizeof(candidate)) {
			goto next;
		}
		memcpy(candidate, start, dir_len);
		if (!slash) {
			candidate[dir_len] = '/';
			memcpy(candidate + dir_len + 1, file, file_len);
		} else {
			memcpy(candidate + dir_len, file, file_len);
		}
		candidate[total_len] = '\0';
		if (access(candidate, exec ? X_OK : R_OK) != -1) {
			return strdup(candidate);
		}
next:
		if (*end == ':') {
			start = end + 1;
		} else {
			break;
		}
	}
	return NULL;
}

char *current_working_dir(void) {
	
	struct mrsh_buffer buf = {0};
	if (mrsh_buffer_reserve(&buf, 256) == NULL) {
		return NULL;
	}
	while (getcwd(buf.data, buf.cap) == NULL) {
		if (errno != ERANGE) {
			return NULL;
		}
		if (mrsh_buffer_reserve(&buf, buf.cap * 2) == NULL) {
			return NULL;
		}
	}
	return mrsh_buffer_steal(&buf);
}
