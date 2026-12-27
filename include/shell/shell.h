#ifndef SHELL_SHELL_H
#define SHELL_SHELL_H

#include <lsh/shell.h>
#include <termios.h>
#include "job.h"
#include "process.h"
#include "shell/trap.h"

struct lsh_variable {
	uint32_t attribs;
	char value[];
};

struct lsh_function {
	struct lsh_command *body;
};

enum lsh_branch_control {
	LSH_BRANCH_BREAK,
	LSH_BRANCH_CONTINUE,
	LSH_BRANCH_RETURN,
	LSH_BRANCH_EXIT,
};

struct lsh_call_frame_priv {
	struct lsh_call_frame pub;

	enum lsh_branch_control branch_control;
	int nloops;
	bool owns_argv;
};

struct lsh_trap {
	struct lsh_trap *next;
	struct lsh_program *program;
	int sig;
	enum lsh_trap_action action;
};

struct lsh_state_priv {
	struct lsh_state pub;
	struct lsh_call_frame_priv initial_frame;
	char *initial_argv[2];

	int term_fd;
	struct lsh_array processes;
	struct lsh_hashtable aliases;
	struct lsh_hashtable variables;
	struct lsh_hashtable functions;

	bool job_control;
	pid_t pgid;
	struct termios term_modes;
	struct lsh_array jobs;
	struct lsh_job *foreground_job;

	struct lsh_trap *traps;

	
	bool child; 
};


struct lsh_context {
	struct lsh_state *state;
	
	
	struct lsh_job *job;
	
	bool background;
};

void function_destroy(struct lsh_function *fn);

struct lsh_call_frame_priv *call_frame_get_priv(struct lsh_call_frame *frame);

struct lsh_state_priv *state_get_priv(struct lsh_state *state);
bool push_frame(struct lsh_state *state, int argc, char **argv);
void pop_frame(struct lsh_state *state);

#endif
