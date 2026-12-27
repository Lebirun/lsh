#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <limits.h>
#include <lsh/buffer.h>
#include <lsh/shell.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "lsh_getopt.h"

static const char getopts_usage[] = "usage: getopts optstring name [arg...]\n";

int builtin_getopts(struct lsh_state *state, int argc, char *argv[]) {
	_lsh_optind = 0;
	if (_lsh_getopt(argc, argv, ":") != -1) {
		fprintf(stderr, "getopts: unknown option -- %c\n", _lsh_optopt);
		fprintf(stderr, getopts_usage);
		return 1;
	}
	if (_lsh_optind + 2 < argc) {
		fprintf(stderr, getopts_usage);
		return 1;
	}

	int optc;
	char **optv;
	if (_lsh_optind + 2 > argc) {
		optc = argc - _lsh_optind - 2;
		optv = &argv[_lsh_optind + 2];
	} else {
		optc = state->frame->argc;
		optv = state->frame->argv;
	}
	char *optstring = argv[_lsh_optind];
	char *name = argv[_lsh_optind + 1];

	const char *optind_str = lsh_env_get(state, "OPTIND", NULL);
	if (optind_str == NULL) {
		fprintf(stderr, "getopts: OPTIND is not defined\n");
		return 1;
	}
	char *endptr;
	long optind_long = strtol(optind_str, &endptr, 10);
	if (endptr[0] != '\0' || optind_long <= 0 || optind_long > INT_MAX) {
		fprintf(stderr, "getopts: OPTIND is not a positive integer\n");
		return 1;
	}
	_lsh_optind = (int)optind_long;

	_lsh_optopt = 0;
	int opt = _lsh_getopt(optc, optv, optstring);

	char optind_fmt[16];
	snprintf(optind_fmt, sizeof(optind_fmt), "%d", _lsh_optind);
	lsh_env_set(state, "OPTIND", optind_fmt, LSH_VAR_ATTRIB_NONE);

	if (_lsh_optopt != 0) {
		if (opt == ':') {
			char value[] = {(char)_lsh_optopt, '\0'};
			lsh_env_set(state, "OPTARG", value, LSH_VAR_ATTRIB_NONE);
		} else if (optstring[0] != ':') {
			lsh_env_unset(state, "OPTARG");
		} else {
			
			
			
			bool opt_exists = false;
			size_t len = strlen(optstring);
			for (size_t i = 0; i < len; ++i) {
				if (optstring[i] == _lsh_optopt) {
					opt_exists = true;
					break;
				}
			}
			if (opt_exists) {
				lsh_env_unset(state, "OPTARG");
			} else {
				char value[] = {(char)_lsh_optopt, '\0'};
				lsh_env_set(state, "OPTARG", value, LSH_VAR_ATTRIB_NONE);
			}
		}
	} else if (_lsh_optarg != NULL) {
		lsh_env_set(state, "OPTARG", _lsh_optarg, LSH_VAR_ATTRIB_NONE);
	} else {
		lsh_env_unset(state, "OPTARG");
	}

	char value[] = {opt == -1 ? (char)'?' : (char)opt, '\0'};
	lsh_env_set(state, name, value, LSH_VAR_ATTRIB_NONE);

	if (opt == -1) {
		return 1;
	}
	return 0;
}
