#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include "lsh_getopt.h"

char *_lsh_optarg = NULL;
int _lsh_optind = 1;
int _lsh_opterr = 1;
int _lsh_optopt = 0;
int _lsh_optpos = 1;

int _lsh_getopt(int argc, char *const argv[], const char *optstring) {
	assert(argv[argc] == NULL);
	_lsh_optarg = NULL;

	if (_lsh_optind == 0) {
		_lsh_optind = 1;
		_lsh_optpos = 1;
	}

	if (_lsh_optind >= argc) {
		return -1;
	}

	if (argv[_lsh_optind][0] != '-') {
		return -1;
	}

	if (argv[_lsh_optind][1] == '\0') {
		return -1;
	}

	if (argv[_lsh_optind][1] == '-') {
		_lsh_optind++;
		return -1;
	}

	const char *c = optstring;
	if (*c == ':') {
		c++;
	}

	_lsh_optopt = 0;
	int opt = argv[_lsh_optind][_lsh_optpos];
	for (; *c != '\0'; c++) {
		if (*c != opt) {
			continue;
		}

		if (c[1] != ':') {
			if (argv[_lsh_optind][_lsh_optpos + 1] == '\0') {
				_lsh_optind++;
				_lsh_optpos = 1;
			} else {
				_lsh_optpos++;
			}
			return opt;
		}

		if (argv[_lsh_optind][_lsh_optpos + 1] != '\0') {
			_lsh_optarg = &argv[_lsh_optind][_lsh_optpos + 1];
		} else {
			if (_lsh_optind + 2 > argc) {
				_lsh_optopt = opt;
				if (_lsh_opterr != 0 && optstring[0] != ':') {
					fprintf(stderr, "%s: Option '%c' requires an argument.\n",
						argv[0], _lsh_optopt);
				}

				return optstring[0] == ':' ? ':' : '?';
			}

			_lsh_optarg = argv[++_lsh_optind];
		}

		_lsh_optind++;
		return opt;
	}

	if (_lsh_opterr != 0 && optstring[0] != ':') {
		fprintf(stderr, "%s: Option '%c' not found.\n", argv[0], opt);
	}

	return '?';
}
