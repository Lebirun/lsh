#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <lsh/shell.h>
#include <stdio.h>
#include <stdlib.h>
#include "builtin.h"
#include "lsh_getopt.h"

static const char pwd_usage[] = "usage: pwd [-L|-P]\n";

int builtin_pwd(struct lsh_state *state, int argc, char *argv[]) {
	_lsh_optind = 0;
	int opt;
	while ((opt = _lsh_getopt(argc, argv, ":LP")) != -1) {
		switch (opt) {
		case 'L':
		case 'P':
			
			break;
		default:
			fprintf(stderr, "pwd: unknown option -- %c\n", _lsh_optopt);
			fprintf(stderr, pwd_usage);
			return 1;
		}
	}

	if (_lsh_optind < argc) {
		fprintf(stderr, pwd_usage);
		return 1;
	}

	const char *pwd = lsh_env_get(state, "PWD", NULL);
	assert(pwd != NULL);
	puts(pwd);

	return 0;
}
