#include <stdio.h>
#include <stdlib.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/job.h"
#include "shell/shell.h"
#include "shell/task.h"

static const char bg_usage[] = "usage: bg [job_id...]\n";

int builtin_bg(struct lsh_state *state, int argc, char *argv[]) {
	_lsh_optind = 0;
	int opt;
	while ((opt = _lsh_getopt(argc, argv, ":")) != -1) {
		switch (opt) {
		default:
			fprintf(stderr, "bg: unknown option -- %c\n", _lsh_optopt);
			fprintf(stderr, bg_usage);
			return EXIT_FAILURE;
		}
	}
	if (_lsh_optind == argc) {
		struct lsh_job *job = job_by_id(state, "%%", true);
		if (!job) {
			return EXIT_FAILURE;
		}
		if (!job_set_foreground(job, false, true)) {
			return EXIT_FAILURE;
		}
		return EXIT_SUCCESS;
	}

	for (int i = _lsh_optind; i < argc; ++i) {
		struct lsh_job *job = job_by_id(state, argv[i], true);
		if (!job) {
			return EXIT_FAILURE;
		}
		if (!job_set_foreground(job, false, true)) {
			return EXIT_FAILURE;
		}
	}
	return EXIT_SUCCESS;
}
