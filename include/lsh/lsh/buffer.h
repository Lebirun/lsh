#ifndef MRSH_BUFFER_H
#define MRSH_BUFFER_H

#include <stdbool.h>
#include <stddef.h>

struct mrsh_buffer {
	char *data;
	size_t len, cap;
};


char *mrsh_buffer_reserve(struct mrsh_buffer *buf, size_t size);

char *mrsh_buffer_add(struct mrsh_buffer *buf, size_t size);
bool mrsh_buffer_append(struct mrsh_buffer *buf, const char *data, size_t size);
bool mrsh_buffer_append_char(struct mrsh_buffer *buf, char c);

char *mrsh_buffer_steal(struct mrsh_buffer *buf);
void mrsh_buffer_finish(struct mrsh_buffer *buf);

#endif
