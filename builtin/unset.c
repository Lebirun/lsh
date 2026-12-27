#define _POSIX_C_SOURCE 200809L
#include <lsh/builtin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/shell.h"

static const char unset_usage[] = "usage: unset [-fv] name...\n";

int builtin_unset(struct lsh_state *state, int argc, char *argv[]) {
	struct lsh_state_priv *priv = state_get_priv(state);

	bool funcs = false;

	_lsh_optind = 0;
	int opt;
	while ((opt = _lsh_getopt(argc, argv, ":fv")) != -1) {
		switch (opt) {
		case 'f':
			funcs = true;
			break;
		case 'v':
			funcs = false;
			break;
		default:
			fprintf(stderr, "unset: unknown option -- %c\n", _lsh_optopt);
			fprintf(stderr, unset_usage);
			return 1;
		}
	}
	if (_lsh_optind >= argc) {
		fprintf(stderr, unset_usage);
		return 1;
	}
	for (int i = _lsh_optind; i < argc; ++i) {
		if (!funcs) {
			uint32_t prev_attribs = 0;
			if (lsh_env_get(state, argv[i], &prev_attribs)) {
				if ((prev_attribs & LSH_VAR_ATTRIB_READONLY)) {
					fprintf(stderr,
						"unset: cannot modify readonly variable %s\n", argv[i]);
					return 1;
				}
				lsh_env_unset(state, argv[i]);
			}
		} else {
			struct lsh_function *oldfn =
				lsh_hashtable_del(&priv->functions, argv[i]);
			function_destroy(oldfn);
		}
	}
	return 0;
}
