#include <stdio.h>
#include <unistd.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/path.h"

static const char exec_usage[] = "usage: exec [command [argument...]]\n";

int builtin_exec(struct lsh_state *state, int argc, char *argv[]) {
	_lsh_optind = 0;
	if (_lsh_getopt(argc, argv, ":") != -1) {
		fprintf(stderr, "exec: unknown option -- %c\n", _lsh_optopt);
		fprintf(stderr, exec_usage);
		return 1;
	}
	if (_lsh_optind == argc) {
		return 0;
	}

	char *path = expand_path(state, argv[_lsh_optind], false, false);
	if (path == NULL) {
		fprintf(stderr, "exec: %s: command not found\n", argv[_lsh_optind]);
		return 127;
	}
	if (access(path, X_OK) != 0) {
		fprintf(stderr, "exec: %s: not executable\n", path);
		return 126;
	}

	execv(path, &argv[_lsh_optind]);
	perror("exec");
	return 1;
}
