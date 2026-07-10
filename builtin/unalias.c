#define _POSIX_C_SOURCE 200809L
#include <lsh/builtin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "mrsh_getopt.h"
#include "shell/shell.h"

static const char unalias_usage[] = "usage: unalias -a|alias-name...\n";

static void free_alias_iterator(const char *key, void *value,
		void *user_data) {
	(void)key;
	(void)user_data;
	free(value);
}

int builtin_unalias(struct mrsh_state *state, int argc, char *argv[]) {
	struct mrsh_state_priv *priv;
	bool all;
	int opt;
	int i;

	priv = state_get_priv(state);
	all = false;

	_mrsh_optind = 0;
	while ((opt = _mrsh_getopt(argc, argv, ":a")) != -1) {
		switch (opt) {
		case 'a':
			all = true;
			break;
		default:
			fprintf(stderr, "unalias: unknown option -- %c\n", _mrsh_optopt);
			fprintf(stderr, unalias_usage);
			return 1;
		}
	}

	if (all) {
		if (_mrsh_optind < argc) {
			fprintf(stderr, unalias_usage);
			return 1;
		}
		mrsh_hashtable_for_each(&priv->aliases, free_alias_iterator, NULL);
		mrsh_hashtable_finish(&priv->aliases);
		return 0;
	}

	if (_mrsh_optind == argc) {
		fprintf(stderr, unalias_usage);
		return 1;
	}

	for (i = _mrsh_optind; i < argc; ++i) {
		free(mrsh_hashtable_del(&priv->aliases, argv[i]));
	}
	return 0;
}
