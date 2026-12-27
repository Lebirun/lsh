#ifndef SHELL_TRAP_H
#define SHELL_TRAP_H

#include <stdbool.h>

struct lsh_state;
struct lsh_program;


#define LSH_NSIG 64

enum lsh_trap_action {
	LSH_TRAP_DEFAULT,
	LSH_TRAP_IGNORE,
	LSH_TRAP_CATCH,
};

bool set_trap(struct lsh_state *state, int sig, enum lsh_trap_action action,
	struct lsh_program *program);
bool set_job_control_traps(struct lsh_state *state, bool enabled);
bool reset_caught_traps(struct lsh_state *state);
bool run_pending_traps(struct lsh_state *state);
bool run_exit_trap(struct lsh_state *state);

#endif
