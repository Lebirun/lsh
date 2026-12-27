#define _POSIX_C_SOURCE 200809L
#include <lsh/builtin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/shell.h"

static const char unalias_usage[] = "usage: unalias -a|alias-name...\n";

static void free_alias_iterator(const char *key, void *value,
		void *user_data) {
	(void)key;
	(void)user_data;
	free(value);
}

int builtin_unalias(struct lsh_state *state, int argc, char *argv[]) {
	struct lsh_state_priv *priv;
	bool all;
	int opt;
	int i;

	priv = state_get_priv(state);
	all = false;

	_lsh_optind = 0;
	while ((opt = _lsh_getopt(argc, argv, ":a")) != -1) {
		switch (opt) {
		case 'a':
			all = true;
			break;
		default:
			fprintf(stderr, "unalias: unknown option -- %c\n", _lsh_optopt);
			fprintf(stderr, unalias_usage);
			return 1;
		}
	}

	if (all) {
		if (_lsh_optind < argc) {
			fprintf(stderr, unalias_usage);
			return 1;
		}
		lsh_hashtable_for_each(&priv->aliases, free_alias_iterator, NULL);
		lsh_hashtable_finish(&priv->aliases);
		return 0;
	}

	if (_lsh_optind == argc) {
		fprintf(stderr, unalias_usage);
		return 1;
	}

	for (i = _lsh_optind; i < argc; ++i) {
		free(lsh_hashtable_del(&priv->aliases, argv[i]));
	}
	return 0;
}
