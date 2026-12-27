#define _POSIX_C_SOURCE 1
#include <assert.h>
#include <lsh/array.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include "shell/process.h"
#include "shell/task.h"

struct lsh_process *process_create(struct lsh_state *state, pid_t pid) {
	struct lsh_state_priv *priv = state_get_priv(state);

	struct lsh_process *proc = calloc(1, sizeof(struct lsh_process));
	proc->pid = pid;
	proc->state = state;
	lsh_array_add(&priv->processes, proc);
	return proc;
}

void process_destroy(struct lsh_process *proc) {
	struct lsh_state_priv *priv = state_get_priv(proc->state);

	for (size_t i = 0; i < priv->processes.len; ++i) {
		if (priv->processes.data[i] == proc) {
			lsh_array_remove(&priv->processes, i);
			break;
		}
	}

	free(proc);
}

int process_poll(struct lsh_process *proc) {
	if (proc->stopped) {
		return TASK_STATUS_STOPPED;
	} else if (!proc->terminated) {
		return TASK_STATUS_WAIT;
	}

	if (WIFEXITED(proc->stat)) {
		return WEXITSTATUS(proc->stat);
	} else if (WIFSIGNALED(proc->stat)) {
		return 129; 
	} else {
		abort();
	}
}

void update_process(struct lsh_state *state, pid_t pid, int stat) {
	struct lsh_state_priv *priv = state_get_priv(state);

	struct lsh_process *proc = NULL;
	bool found = false;
	for (size_t i = 0; i < priv->processes.len; ++i) {
		proc = priv->processes.data[i];
		if (proc->pid == pid) {
			found = true;
			break;
		}
	}
	if (!found) {
		return;
	}

	if (WIFEXITED(stat) || WIFSIGNALED(stat)) {
		proc->terminated = true;
		proc->stat = stat;
	} else if (WIFSTOPPED(stat)) {
		proc->stopped = true;
		proc->signal = WSTOPSIG(stat);
	} else {
		abort();
	}
}
