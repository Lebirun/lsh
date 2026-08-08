#ifndef SHELL_SHELL_H
#define SHELL_SHELL_H

#include <lsh/shell.h>
#include <termios.h>
#include "job.h"
#include "process.h"
#include "shell/trap.h"

struct mrsh_variable {
	uint32_t attribs;
	char value[];
};

struct mrsh_function {
	struct mrsh_command *body;
};

enum mrsh_branch_control {
	MRSH_BRANCH_BREAK,
	MRSH_BRANCH_CONTINUE,
	MRSH_BRANCH_RETURN,
	MRSH_BRANCH_EXIT,
};

struct mrsh_call_frame_priv {
	struct mrsh_call_frame pub;

	enum mrsh_branch_control branch_control;
	int nloops;
	bool owns_argv;
};

struct mrsh_trap {
	struct mrsh_trap *next;
	struct mrsh_program *program;
	int sig;
	enum mrsh_trap_action action;
};

struct mrsh_state_priv {
	struct mrsh_state pub;
	struct mrsh_call_frame_priv initial_frame;
	char *initial_argv[2];

	int term_fd;
	struct mrsh_array processes;
	struct mrsh_hashtable aliases; 
	struct mrsh_hashtable variables; 
	struct mrsh_hashtable functions; 

	bool job_control;
	pid_t pgid;
	struct termios term_modes;
	struct mrsh_array jobs; 
	struct mrsh_job *foreground_job;

	struct mrsh_trap *traps;

	
	bool child; 
};


struct mrsh_context {
	struct mrsh_state *state;
	
	
	struct mrsh_job *job;
	
	bool background;
};

void function_destroy(struct mrsh_function *fn);

struct mrsh_call_frame_priv *call_frame_get_priv(struct mrsh_call_frame *frame);

struct mrsh_state_priv *state_get_priv(struct mrsh_state *state);
void push_frame(struct mrsh_state *state, int argc, const char *argv[]);
void pop_frame(struct mrsh_state *state);

#endif
