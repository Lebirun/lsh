#ifndef SHELL_PROCESS_H
#define SHELL_PROCESS_H

#include <lsh/shell.h>
#include <stdbool.h>
#include <sys/types.h>


struct mrsh_process {
	pid_t pid;
	struct mrsh_state *state;
	bool stopped;
	bool terminated;
	int stat; 
	int signal; 
};


struct mrsh_process *process_create(struct mrsh_state *state, pid_t pid);
void process_destroy(struct mrsh_process *process);

int process_poll(struct mrsh_process *process);


void update_process(struct mrsh_state *state, pid_t pid, int stat);

#endif
