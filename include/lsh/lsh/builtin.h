#ifndef LSH_PUBLIC_BUILTIN_H
#define LSH_PUBLIC_BUILTIN_H

#include <stdbool.h>
#include <lsh/shell.h>

bool lsh_has_builtin(const char *name);
bool lsh_has_special_builtin(const char *name);
int lsh_run_builtin(struct lsh_state *state, int argc, char *argv[]);

struct lsh_init_args {
	const char *command_file;
	const char *command_str;
};

int lsh_process_args(struct lsh_state *state, struct lsh_init_args *args,
	int argc, char *argv[]);

#endif
