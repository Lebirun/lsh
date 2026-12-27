#define _POSIX_C_SOURCE 200809L
#include <lsh/builtin.h>
#include <shell/path.h>
#include <stdlib.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/shell.h"

static const char type_usage[] = "usage: type name...\n";

int builtin_type(struct lsh_state *state, int argc, char *argv[]) {
	struct lsh_state_priv *priv = state_get_priv(state);

	_lsh_optind = 0;
	if (_lsh_getopt(argc, argv, ":") != -1) {
		fprintf(stderr, "type: unknown option -- %c\n", _lsh_optopt);
		fprintf(stderr, type_usage);
		return 1;
	}
	if (_lsh_optind == argc) {
		fprintf(stderr, type_usage);
		return 1;
	}

	bool error = false;
	for (int i = _lsh_optind; i < argc; ++i) {
		char *name = argv[i];

		char *alias = lsh_hashtable_get(&priv->aliases, name);
		if (alias != NULL) {
			fprintf(stdout, "%s is an alias for %s\n", name, alias);
			continue;
		}

		if (lsh_has_special_builtin(name)) {
			fprintf(stdout, "%s is a special shell builtin\n", name);
			continue;
		}

		if (lsh_has_builtin(name)) {
			fprintf(stdout, "%s is a shell builtin\n", name);
			continue;
		}

		char *path = expand_path(state, name, true, false);
		if (path != NULL) {
			fprintf(stdout, "%s is %s\n", name, path);
			free(path);
			continue;
		}

		fprintf(stdout, "%s: not found\n", name);
		error = true;
	}

	return error ? 1 : 0;
}
