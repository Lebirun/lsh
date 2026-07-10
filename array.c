#include <assert.h>
#include <lsh/array.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_SIZE 2

bool mrsh_array_reserve(struct mrsh_array *array, size_t new_cap) {
	void *new_data;

	if (array->cap >= new_cap) {
		return true;
	}

	new_data = realloc(array->data, new_cap * sizeof(void *));
	if (new_data == NULL) {
		return false;
	}
	array->data = new_data;
	array->cap = new_cap;
	return true;
}

ssize_t mrsh_array_add(struct mrsh_array *array, void *value) {
	size_t new_cap;
	size_t i;

	assert(array->len <= array->cap);

	if (array->len == array->cap) {
		new_cap = 2 * array->cap;
		if (new_cap < INITIAL_SIZE) {
			new_cap = INITIAL_SIZE;
		}
		if (!mrsh_array_reserve(array, new_cap)) {
			return -1;
		}
	}

	i = array->len;
	array->data[i] = value;
	array->len++;
	return i;
}

void mrsh_array_remove(struct mrsh_array *array, size_t index) {
	void *new_data;
	size_t new_cap;

	assert(index < array->len);
	if (index + 1 < array->len) {
		memmove(&array->data[index], &array->data[index + 1],
			(array->len - index - 1) * sizeof(void *));
	}
	array->len--;
	if (array->len == 0) {
		mrsh_array_finish(array);
		return;
	}
	if (array->cap <= INITIAL_SIZE || array->len > array->cap / 4) {
		return;
	}
	new_cap = array->cap / 2;
	new_data = realloc(array->data, new_cap * sizeof(void *));
	if (new_data != NULL) {
		array->data = new_data;
		array->cap = new_cap;
	}
}

void mrsh_array_finish(struct mrsh_array *array) {
	free(array->data);
	array->data = NULL;
	array->cap = array->len = 0;
}
