#ifndef SHELL_JOB_H
#define SHELL_JOB_H

#include <lsh/array.h>
#include <stdbool.h>
#include <sys/types.h>
#include <termios.h>

struct mrsh_node;
struct mrsh_state;
struct mrsh_process;


struct mrsh_job {
	struct mrsh_node *node;
	pid_t pgid;
	int job_id;
	struct termios term_modes; 
	struct mrsh_state *state;
	struct mrsh_array processes; 

	bool pending_notification; 
	int last_status;
};


struct mrsh_job *job_create(struct mrsh_state *state,
	const struct mrsh_node *node);
void job_set_node(struct mrsh_job *job, const struct mrsh_node *node);
void job_destroy(struct mrsh_job *job);

void job_add_process(struct mrsh_job *job, struct mrsh_process *proc);

int job_poll(struct mrsh_job *job);

int job_wait(struct mrsh_job *job);

int job_wait_process(struct mrsh_process *proc);

bool job_set_foreground(struct mrsh_job *job, bool foreground, bool cont);


bool init_job_child_process(struct mrsh_state *state);

bool refresh_jobs_status(struct mrsh_state *state);

struct mrsh_job *job_by_id(struct mrsh_state *state,
		const char *id, bool interactive);

const char *job_state_str(struct mrsh_job *job, bool r);

void broadcast_sighup_to_jobs(struct mrsh_state *state);

#endif
