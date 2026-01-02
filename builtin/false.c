#include <lsh/shell.h>
#include <stdlib.h>
#include "builtin.h"

int builtin_false(struct mrsh_state *state, int argc, char *argv[]) {
	(void)state;
	(void)argc;
	(void)argv;
	return 1;
}
