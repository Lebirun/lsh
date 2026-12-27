#ifndef SHELL_PROCESS_H
#define SHELL_PROCESS_H

#include <lsh/shell.h>
#include <stdbool.h>
#include <sys/types.h>


struct lsh_process {
	pid_t pid;
	struct lsh_state *state;
	bool stopped;
	bool terminated;
	int stat; 
	int signal; 
};


struct lsh_process *process_create(struct lsh_state *state, pid_t pid);
void process_destroy(struct lsh_process *process);

int process_poll(struct lsh_process *process);


void update_process(struct lsh_state *state, pid_t pid, int stat);

#endif
