#ifndef LSH_PUBLIC_HASHTABLE_H
#define LSH_PUBLIC_HASHTABLE_H

#include <stddef.h>

struct lsh_hashtable_entry {
	struct lsh_hashtable_entry *next;
	unsigned int hash;
	char *key;
	void *value;
};

struct lsh_hashtable {
	struct lsh_hashtable_entry **buckets;
	size_t buckets_len;
	size_t len;
};

typedef void (*lsh_hashtable_iterator_func)(const char *key, void *value,
	void *user_data);

void lsh_hashtable_finish(struct lsh_hashtable *table);
void *lsh_hashtable_get(struct lsh_hashtable *table, const char *key);
void *lsh_hashtable_set(struct lsh_hashtable *table, const char *key,
	void *value);
void *lsh_hashtable_del(struct lsh_hashtable *table, const char *key);

void lsh_hashtable_for_each(struct lsh_hashtable *table,
	lsh_hashtable_iterator_func iterator, void *user_data);

#endif
