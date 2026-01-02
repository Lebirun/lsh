#ifndef SHELL_PATH_H
#define SHELL_PATH_H

#include <lsh/shell.h>
#include <stdbool.h>


char *expand_path(struct mrsh_state *state, const char *file, bool exec,
	bool default_path);

char *current_working_dir(void);

#endif
