#ifndef LSH_PUBLIC_BUFFER_H
#define LSH_PUBLIC_BUFFER_H

#include <stdbool.h>
#include <stddef.h>

struct lsh_buffer {
	char *data;
	size_t len, cap;
};


char *lsh_buffer_reserve(struct lsh_buffer *buf, size_t size);

char *lsh_buffer_add(struct lsh_buffer *buf, size_t size);
bool lsh_buffer_append(struct lsh_buffer *buf, const char *data, size_t size);
bool lsh_buffer_append_char(struct lsh_buffer *buf, char c);

char *lsh_buffer_steal(struct lsh_buffer *buf);
void lsh_buffer_finish(struct lsh_buffer *buf);

#endif
