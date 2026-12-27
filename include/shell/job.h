#ifndef SHELL_JOB_H
#define SHELL_JOB_H

#include <lsh/array.h>
#include <stdbool.h>
#include <sys/types.h>
#include <termios.h>

struct lsh_node;
struct lsh_state;
struct lsh_process;


struct lsh_job {
	struct lsh_node *node;
	pid_t pgid;
	int job_id;
	struct termios term_modes; 
	struct lsh_state *state;
	struct lsh_array processes;

	bool pending_notification; 
	int last_status;
};


struct lsh_job *job_create(struct lsh_state *state,
	const struct lsh_node *node);
void job_set_node(struct lsh_job *job, const struct lsh_node *node);
void job_destroy(struct lsh_job *job);

void job_add_process(struct lsh_job *job, struct lsh_process *proc);

int job_poll(struct lsh_job *job);

int job_wait(struct lsh_job *job);

int job_wait_process(struct lsh_process *proc);

bool job_set_foreground(struct lsh_job *job, bool foreground, bool cont);


bool init_job_child_process(struct lsh_state *state);

bool refresh_jobs_status(struct lsh_state *state);

struct lsh_job *job_by_id(struct lsh_state *state,
		const char *id, bool interactive);

const char *job_state_str(struct lsh_job *job, bool r);

void broadcast_sighup_to_jobs(struct lsh_state *state);

#endif
