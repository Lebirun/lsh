#define _POSIX_C_SOURCE 200809L
#include <lsh/hashtable.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_BUCKETS 8

static unsigned int djb2(const char *str) {
	unsigned int hash;
	char c;

	hash = 5381;
	while ((c = *str++)) {
		hash = ((hash << 5) + hash) + c;
	}
	return hash;
}

static size_t bucket_index(unsigned int hash, size_t buckets_len) {
	return hash & (buckets_len - 1);
}

static bool hashtable_resize(struct mrsh_hashtable *table, size_t buckets_len) {
	struct mrsh_hashtable_entry **buckets;
	struct mrsh_hashtable_entry *entry;
	struct mrsh_hashtable_entry *next;
	size_t i;
	size_t bucket;

	buckets = calloc(buckets_len, sizeof(*buckets));
	if (buckets == NULL) {
		return false;
	}
	for (i = 0; i < table->buckets_len; i++) {
		entry = table->buckets[i];
		while (entry != NULL) {
			next = entry->next;
			bucket = bucket_index(entry->hash, buckets_len);
			entry->next = buckets[bucket];
			buckets[bucket] = entry;
			entry = next;
		}
	}
	free(table->buckets);
	table->buckets = buckets;
	table->buckets_len = buckets_len;
	return true;
}

void *__attribute__((section(".text.hot.user"))) mrsh_hashtable_get(
		struct mrsh_hashtable *table, const char *key) {
	unsigned int hash;
	size_t bucket;
	struct mrsh_hashtable_entry *entry;

	if (table->buckets_len == 0) {
		return NULL;
	}
	hash = djb2(key);
	bucket = bucket_index(hash, table->buckets_len);
	entry = table->buckets[bucket];

	while (entry != NULL) {
		if (entry->hash == hash && strcmp(entry->key, key) == 0) {
			return entry->value;
		}
		entry = entry->next;
	}

	return NULL;
}

void *mrsh_hashtable_set(struct mrsh_hashtable *table, const char *key,
		void *value) {
	unsigned int hash;
	size_t bucket;
	size_t key_len;
	size_t buckets_len;
	struct mrsh_hashtable_entry *entry;
	void *old_value;

	hash = djb2(key);
	entry = NULL;
	if (table->buckets_len > 0) {
		bucket = bucket_index(hash, table->buckets_len);
		entry = table->buckets[bucket];
	}
	while (entry != NULL) {
		if (entry->hash == hash && strcmp(entry->key, key) == 0) {
			break;
		}
		entry = entry->next;
	}

	if (entry == NULL) {
		if (table->buckets_len == 0) {
			if (!hashtable_resize(table, INITIAL_BUCKETS)) {
				return NULL;
			}
		} else if (table->len >= table->buckets_len * 2) {
			buckets_len = table->buckets_len * 2;
			if (buckets_len > table->buckets_len) {
				hashtable_resize(table, buckets_len);
			}
		}
		key_len = strlen(key);
		entry = malloc(sizeof(*entry) + key_len + 1);
		if (entry == NULL) {
			return NULL;
		}
		entry->hash = hash;
		entry->key = (char *)(entry + 1);
		memcpy(entry->key, key, key_len + 1);
		bucket = bucket_index(hash, table->buckets_len);
		entry->next = table->buckets[bucket];
		table->buckets[bucket] = entry;
		entry->value = NULL;
		table->len++;
	}

	old_value = entry->value;
	entry->value = value;
	return old_value;
}

static void hashtable_entry_destroy(struct mrsh_hashtable_entry *entry) {
	if (entry == NULL) {
		return;
	}
	free(entry);
}

void *mrsh_hashtable_del(struct mrsh_hashtable *table, const char *key) {
	unsigned int hash;
	size_t bucket;
	struct mrsh_hashtable_entry *entry;
	struct mrsh_hashtable_entry *previous;
	void *old_value;

	if (table->buckets_len == 0) {
		return NULL;
	}
	hash = djb2(key);
	bucket = bucket_index(hash, table->buckets_len);
	entry = table->buckets[bucket];
	previous = NULL;
	while (entry != NULL) {
		if (entry->hash == hash && strcmp(entry->key, key) == 0) {
			break;
		}
		previous = entry;
		entry = entry->next;
	}

	if (entry == NULL) {
		return NULL;
	}

	if (previous != NULL) {
		previous->next = entry->next;
	} else {
		table->buckets[bucket] = entry->next;
	}
	old_value = entry->value;
	hashtable_entry_destroy(entry);
	table->len--;
	if (table->len == 0) {
		free(table->buckets);
		table->buckets = NULL;
		table->buckets_len = 0;
	} else if (table->buckets_len > INITIAL_BUCKETS &&
			table->len <= table->buckets_len / 2) {
		hashtable_resize(table, table->buckets_len / 2);
	}
	return old_value;
}

void mrsh_hashtable_finish(struct mrsh_hashtable *table) {
	struct mrsh_hashtable_entry *entry;
	struct mrsh_hashtable_entry *next;
	size_t i;

	for (i = 0; i < table->buckets_len; i++) {
		entry = table->buckets[i];
		while (entry != NULL) {
			next = entry->next;
			hashtable_entry_destroy(entry);
			entry = next;
		}
	}
	free(table->buckets);
	table->buckets = NULL;
	table->buckets_len = 0;
	table->len = 0;
}

void mrsh_hashtable_for_each(struct mrsh_hashtable *table,
		mrsh_hashtable_iterator_func iterator, void *user_data) {
	struct mrsh_hashtable_entry *entry;
	struct mrsh_hashtable_entry *next;
	size_t i;

	for (i = 0; i < table->buckets_len; i++) {
		entry = table->buckets[i];
		while (entry != NULL) {
			next = entry->next;
			iterator(entry->key, entry->value, user_data);
			entry = next;
		}
	}
}
