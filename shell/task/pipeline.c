#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell/task.h"


static struct mrsh_process *init_child(struct mrsh_context *ctx, pid_t pid) {
	struct mrsh_process *proc = process_create(ctx->state, pid);
	if (ctx->state->options & MRSH_OPT_MONITOR) {
		job_add_process(ctx->job, proc);

		if (ctx->state->interactive && !ctx->background) {
			job_set_foreground(ctx->job, true, false);
		}
	}
	return proc;
}

int run_pipeline(struct mrsh_context *ctx, struct mrsh_pipeline *pl) {
	struct mrsh_state_priv *priv = state_get_priv(ctx->state);
	struct mrsh_context child_ctx;
	struct mrsh_array procs;
	struct mrsh_command *cmd;
	struct mrsh_process *proc;
	int created_job;
	int status;
	int next_stdin;
	int cur_stdin;
	int cur_stdout;
	int fds[2];
	pid_t pid;
	int ret;
	const struct mrsh_node *job_node;
	size_t i;

	child_ctx = *ctx;
	created_job = 0;
	if (child_ctx.job == NULL && (ctx->state->options & MRSH_OPT_MONITOR)) {
		job_node = ctx->background ? &pl->and_or_list.node : NULL;
		child_ctx.job = job_create(ctx->state, job_node);
		created_job = 1;
	}

	assert(pl->commands.len > 0);
	if (pl->commands.len == 1) {
		ret = run_command(&child_ctx, pl->commands.data[0]);
		if (pl->bang && ret >= 0) {
			ret = !ret;
		}
		if (created_job && !ctx->background) {
			status = job_poll(child_ctx.job);
			if (status >= 0 || ret == TASK_STATUS_ERROR) {
				job_destroy(child_ctx.job);
			} else {
				job_set_node(child_ctx.job, &pl->and_or_list.node);
			}
		}
		return ret;
	}

	memset(&procs, 0, sizeof(procs));
	mrsh_array_reserve(&procs, pl->commands.len);
	next_stdin = -1;
	cur_stdin = -1;
	cur_stdout = -1;
	for (i = 0; i < pl->commands.len; ++i) {
		cmd = pl->commands.data[i];

		if (i < pl->commands.len - 1) {
			if (pipe(fds) != 0) {
				perror("pipe");
				ret = TASK_STATUS_ERROR;
				goto cleanup;
			}

			
			
			assert(next_stdin == -1 && cur_stdout == -1);
			next_stdin = fds[0];
			cur_stdout = fds[1];
		}

		pid = fork();
		if (pid < 0) {
			ret = TASK_STATUS_ERROR;
			goto cleanup;
		} else if (pid == 0) {
			priv->child = true;

			init_child(&child_ctx, getpid());
			if (ctx->state->options & MRSH_OPT_MONITOR) {
				init_job_child_process(ctx->state);
			}

			if (next_stdin >= 0) {
				close(next_stdin);
			}

			if (i > 0 && cur_stdin != STDIN_FILENO) {
				if (dup2(cur_stdin, STDIN_FILENO) < 0) {
					fprintf(stderr, "failed to duplicate stdin: %s\n",
						strerror(errno));
					return false;
				}
				close(cur_stdin);
			}

			if (i < pl->commands.len - 1 && cur_stdout != STDOUT_FILENO) {
				if (dup2(cur_stdout, STDOUT_FILENO) < 0) {
					fprintf(stderr, "failed to duplicate stdout: %s\n",
						strerror(errno));
					return false;
				}
				close(cur_stdout);
			}

			ret = run_command(&child_ctx, cmd);
			if (ret < 0) {
				exit(127);
			}

			exit(ret);
		}

		proc = init_child(&child_ctx, pid);
		mrsh_array_add(&procs, proc);

		if (cur_stdin >= 0) {
			close(cur_stdin);
			cur_stdin = -1;
		}
		if (cur_stdout >= 0) {
			close(cur_stdout);
			cur_stdout = -1;
		}

		cur_stdin = next_stdin;
		next_stdin = -1;
	}

	assert(next_stdin == -1 && cur_stdout == -1 && cur_stdin == -1);

	ret = 0;
	for (i = 0; i < procs.len; ++i) {
		proc = procs.data[i];
		ret = job_wait_process(proc);
		if (ret < 0) {
			break;
		}
	}

	if (!(ctx->state->options & MRSH_OPT_MONITOR)) {
		for (i = 0; i < procs.len; ++i) {
			process_destroy(procs.data[i]);
		}
	}

cleanup:
	if (next_stdin >= 0) {
		close(next_stdin);
	}
	if (cur_stdin >= 0) {
		close(cur_stdin);
	}
	if (cur_stdout >= 0) {
		close(cur_stdout);
	}
	if (created_job && !ctx->background) {
		status = job_poll(child_ctx.job);
		if (status >= 0 || ret == TASK_STATUS_ERROR) {
			job_destroy(child_ctx.job);
		} else {
			job_set_node(child_ctx.job, &pl->and_or_list.node);
		}
	}
	mrsh_array_finish(&procs);
	if (pl->bang && ret >= 0) {
		ret = !ret;
	}
	return ret;
}
