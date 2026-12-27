#ifndef LSH_PUBLIC_ARRAY_H
#define LSH_PUBLIC_ARRAY_H

#include <stdbool.h>
#include <stddef.h>
#include <sys/types.h>

struct lsh_array {
	void **data;
	size_t len, cap;
};

bool lsh_array_reserve(struct lsh_array *array, size_t size);
ssize_t lsh_array_add(struct lsh_array *array, void *value);
void lsh_array_remove(struct lsh_array *array, size_t index);
void lsh_array_finish(struct lsh_array *array);

#endif
