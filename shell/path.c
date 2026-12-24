#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <lsh/buffer.h>
#include <lsh/shell.h>
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <unistd.h>
#include "shell/path.h"

char *expand_path(struct mrsh_state *state, const char *file, bool exec,
		bool default_path) {
	const char *start;
	const char *end;
	char *path = NULL;
	char *candidate = NULL;
	char *grown;
	size_t capacity = 0;
	size_t dir_len;
	size_t file_size;
	size_t size;
	int mode;

	if (file[0] == '\0') {
		return NULL;
	}
	if (strchr(file, '/')) {
		return strdup(file);
	}

	if (default_path) {
		size = confstr(_CS_PATH, NULL, 0);
		if (size == 0) {
			return NULL;
		}
		path = malloc(size);
		if (path == NULL || confstr(_CS_PATH, path, size) != size) {
			free(path);
			return NULL;
		}
		start = path;
	} else {
		start = mrsh_env_get(state, "PATH", NULL);
		if (start == NULL) {
			return NULL;
		}
	}

	file_size = strlen(file) + 1;
	mode = exec ? X_OK : R_OK;
	do {
		dir_len = strcspn(start, ":");
		end = start + dir_len;
		size = dir_len + file_size;
		if (dir_len > 0 && start[dir_len - 1] != '/') {
			size++;
		}
		if (size > capacity) {
			grown = realloc(candidate, size);
			if (grown == NULL) {
				break;
			}
			candidate = grown;
			capacity = size;
		}
		memcpy(candidate, start, dir_len);
		if (size > dir_len + file_size) {
			candidate[dir_len++] = '/';
		}
		memcpy(candidate + dir_len, file, file_size);
		if (access(candidate, mode) == 0) {
			free(path);
			return candidate;
		}
		start = *end == ':' ? end + 1 : NULL;
	} while (start != NULL);

	free(candidate);
	free(path);
	return NULL;
}

char *current_working_dir(void) {
	struct mrsh_buffer buf = {0};
	if (mrsh_buffer_reserve(&buf, 256) == NULL) {
		return NULL;
	}
	while (getcwd(buf.data, buf.cap) == NULL) {
		if (errno != ERANGE ||
				mrsh_buffer_reserve(&buf, buf.cap * 2) == NULL) {
			mrsh_buffer_finish(&buf);
			return NULL;
		}
	}
	return mrsh_buffer_steal(&buf);
}
