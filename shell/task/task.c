#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <lsh/ast.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell/shell.h"
#include "shell/task.h"
#include "shell/trap.h"

static int run_subshell(struct lsh_context *ctx, struct lsh_array *array) {
	struct lsh_state_priv *priv = state_get_priv(ctx->state);
	struct lsh_process *proc;
	pid_t pid;
	int ret;

	pid = fork();
	if (pid < 0) {
		perror("fork");
		return TASK_STATUS_ERROR;
	} else if (pid == 0) {
		priv->child = true;

		reset_caught_traps(ctx->state);

		if (!(ctx->state->options & LSH_OPT_MONITOR)) {
			
			int fd = open("/dev/null", O_CLOEXEC | O_RDONLY);
			if (fd < 0) {
				fprintf(stderr, "failed to open /dev/null: %s\n",
					strerror(errno));
				exit(1);
			}
			if (fd != STDIN_FILENO) {
				dup2(fd, STDIN_FILENO);
				close(fd);
			}
		}

		int ret = run_command_list_array(ctx, array);
		if (ret < 0) {
			exit(127);
		}

		if (ctx->state->exit >= 0) {
			exit(ctx->state->exit);
		}
		exit(ret);
	}

	proc = process_create(ctx->state, pid);
	ret = job_wait_process(proc);
	process_destroy(proc);
	return ret;
}

static int run_if_clause(struct lsh_context *ctx, struct lsh_if_clause *ic) {
	int ret = run_command_list_array(ctx, &ic->condition);
	if (ret < 0) {
		return ret;
	}

	if (ret == 0) {
		return run_command_list_array(ctx, &ic->body);
	} else {
		if (ic->else_part) {
			return run_command(ctx, ic->else_part);
		}
		return 0;
	}
}

static int run_loop_clause(struct lsh_context *ctx, struct lsh_loop_clause *lc) {
	struct lsh_call_frame_priv *frame_priv =
		call_frame_get_priv(ctx->state->frame);
	int loop_num = ++frame_priv->nloops;

	int loop_ret = 0;
	while (ctx->state->exit == -1) {
		int ret = run_command_list_array(ctx, &lc->condition);
		if (ret == TASK_STATUS_INTERRUPTED) {
			goto interrupt;
		} else if (ret < 0) {
			return ret;
		}

		bool break_loop;
		switch (lc->type) {
		case LSH_LOOP_WHILE:
			break_loop = ret > 0;
			break;
		case LSH_LOOP_UNTIL:
			break_loop = ret == 0;
			break;
		}
		if (break_loop) {
			break;
		}

		loop_ret = run_command_list_array(ctx, &lc->body);
		if (loop_ret == TASK_STATUS_INTERRUPTED) {
			goto interrupt;
		} else if (loop_ret < 0) {
			return loop_ret;
		}

		continue;

interrupt:
		if (frame_priv->nloops < loop_num) {
			loop_ret = TASK_STATUS_INTERRUPTED; 
			break;
		}
		switch (frame_priv->branch_control) {
		case LSH_BRANCH_BREAK:
		case LSH_BRANCH_RETURN:
		case LSH_BRANCH_EXIT:
			break_loop = true;
			loop_ret = 0;
			break;
		case LSH_BRANCH_CONTINUE:
			break;
		}
		if (break_loop) {
			break;
		}
	}

	--frame_priv->nloops;
	return loop_ret;
}

static int run_for_clause(struct lsh_context *ctx, struct lsh_for_clause *fc) {
	struct lsh_call_frame_priv *frame_priv =
		call_frame_get_priv(ctx->state->frame);
	int loop_num;
	struct lsh_array fields;
	struct lsh_word *word;
	int loop_ret;
	int ret;
	bool break_loop;
	size_t word_index;
	size_t i;

	loop_num = ++frame_priv->nloops;
	break_loop = false;
	memset(&fields, 0, sizeof(fields));
	for (i = 0; i < fc->word_list.len; i++) {
		word = fc->word_list.data[i];
		ret = expand_word(ctx, word, &fields);
		if (ret < 0) {
			loop_ret = ret;
			goto cleanup;
		}
	}

	loop_ret = 0;
	word_index = 0;
	while (ctx->state->exit == -1) {
		if (word_index == fields.len) {
			break;
		}

		lsh_env_set(ctx->state, fc->name, fields.data[word_index],
			LSH_VAR_ATTRIB_NONE);
		word_index++;

		loop_ret = run_command_list_array(ctx, &fc->body);
		if (loop_ret == TASK_STATUS_INTERRUPTED) {
			goto interrupt;
		} else if (loop_ret < 0) {
			goto cleanup;
		}

		continue;

interrupt:
		if (frame_priv->nloops < loop_num) {
			loop_ret = TASK_STATUS_INTERRUPTED; 
			break;
		}
		break_loop = false;
		switch (frame_priv->branch_control) {
		case LSH_BRANCH_BREAK:
		case LSH_BRANCH_RETURN:
		case LSH_BRANCH_EXIT:
			break_loop = true;
			loop_ret = 0;
			break;
		case LSH_BRANCH_CONTINUE:
			break;
		}
		if (break_loop) {
			break;
		}
	}

cleanup:
	for (i = 0; i < fields.len; i++) {
		free(fields.data[i]);
	}
	lsh_array_finish(&fields);

	--frame_priv->nloops;
	return loop_ret;
}

static int run_case_clause(struct lsh_context *ctx, struct lsh_case_clause *cc) {
	struct lsh_word *word = lsh_word_copy(cc->word);
	expand_tilde(ctx->state, &word, false);
	int ret = run_word(ctx, &word);
	if (ret < 0) {
		lsh_word_destroy(word);
		return ret;
	}
	char *word_str = lsh_word_str(word);
	lsh_word_destroy(word);

	int case_ret = 0;
	for (size_t i = 0; i < cc->items.len; ++i) {
		struct lsh_case_item *ci = cc->items.data[i];

		bool selected = false;
		for (size_t j = 0; j < ci->patterns.len; ++j) {
			
			struct lsh_word **word_ptr =
				(struct lsh_word **)&ci->patterns.data[j];
			expand_tilde(ctx->state, word_ptr, false);
			int ret = run_word(ctx, word_ptr);
			if (ret < 0) {
				return ret;
			}
			char *pattern = word_to_pattern(*word_ptr);
			if (pattern != NULL) {
				selected = fnmatch(pattern, word_str, 0) == 0;
				free(pattern);
			} else {
				char *str = lsh_word_str(*word_ptr);
				selected = strcmp(str, word_str) == 0;
				free(str);
			}
			if (selected) {
				break;
			}
		}

		if (selected) {
			case_ret = run_command_list_array(ctx, &ci->body);
			break;
		}
	}

	free(word_str);
	return case_ret;
}

static int run_function_definition(struct lsh_context *ctx,
		struct lsh_function_definition *fnd) {
	struct lsh_state_priv *priv = state_get_priv(ctx->state);

	struct lsh_function *fn = calloc(1, sizeof(struct lsh_function));
	fn->body = lsh_command_copy(fnd->body);
	struct lsh_function *old_fn =
		lsh_hashtable_set(&priv->functions, fnd->name, fn);
	function_destroy(old_fn);
	return 0;
}

int run_command(struct lsh_context *ctx, struct lsh_command *cmd) {
	switch (cmd->type) {
	case LSH_SIMPLE_COMMAND:;
		struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);
		return run_simple_command(ctx, sc);
	case LSH_BRACE_GROUP:;
		struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
		return run_command_list_array(ctx, &bg->body);
	case LSH_SUBSHELL:;
		struct lsh_subshell *s = lsh_command_get_subshell(cmd);
		return run_subshell(ctx, &s->body);
	case LSH_IF_CLAUSE:;
		struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
		return run_if_clause(ctx, ic);
	case LSH_LOOP_CLAUSE:;
		struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
		return run_loop_clause(ctx, lc);
	case LSH_FOR_CLAUSE:;
		struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);
		return run_for_clause(ctx, fc);
	case LSH_CASE_CLAUSE:;
		struct lsh_case_clause *cc =
			lsh_command_get_case_clause(cmd);
		return run_case_clause(ctx, cc);
	case LSH_FUNCTION_DEFINITION:;
		struct lsh_function_definition *fnd =
			lsh_command_get_function_definition(cmd);
		return run_function_definition(ctx, fnd);
	}
	abort();
}

int run_and_or_list(struct lsh_context *ctx, struct lsh_and_or_list *and_or_list) {
	switch (and_or_list->type) {
	case LSH_AND_OR_LIST_PIPELINE:;
		struct lsh_pipeline *pl = lsh_and_or_list_get_pipeline(and_or_list);
		return run_pipeline(ctx, pl);
	case LSH_AND_OR_LIST_BINOP:;
		struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
		int left_status = run_and_or_list(ctx, binop->left);
		switch (binop->type) {
		case LSH_BINOP_AND:
			if (left_status != 0) {
				return left_status;
			}
			break;
		case LSH_BINOP_OR:
			if (left_status == 0) {
				return 0;
			}
			break;
		}
		return run_and_or_list(ctx, binop->right);
	}
	abort();
}


static struct lsh_process *init_async_child(struct lsh_context *ctx, pid_t pid) {
	struct lsh_process *proc = process_create(ctx->state, pid);

	if (ctx->state->options & LSH_OPT_MONITOR) {
		job_add_process(ctx->job, proc);
	}

	return proc;
}

int run_command_list_array(struct lsh_context *ctx, struct lsh_array *array) {
	struct lsh_state *state = ctx->state;
	struct lsh_state_priv *priv = state_get_priv(state);

	int ret = 0;
	for (size_t i = 0; i < array->len; ++i) {
		struct lsh_command_list *list = array->data[i];
		if (list->ampersand) {
			struct lsh_context child_ctx = *ctx;
			child_ctx.background = true;
			if (child_ctx.job == NULL) {
				child_ctx.job = job_create(state, &list->node);
			}

			pid_t pid = fork();
			if (pid < 0) {
				perror("fork");
				return TASK_STATUS_ERROR;
			} else if (pid == 0) {
				ctx = NULL; 
				priv->child = true;

				init_async_child(&child_ctx, getpid());
				if (state->options & LSH_OPT_MONITOR) {
					init_job_child_process(state);
				}

				if (!(state->options & LSH_OPT_MONITOR)) {
					
					int fd = open("/dev/null", O_CLOEXEC | O_RDONLY);
					if (fd < 0) {
						fprintf(stderr, "failed to open /dev/null: %s\n",
							strerror(errno));
						exit(1);
					}
					if (fd != STDIN_FILENO) {
						dup2(fd, STDIN_FILENO);
						close(fd);
					}
				}

				int ret = run_and_or_list(&child_ctx, list->and_or_list);
				if (ret < 0) {
					exit(127);
				}
				exit(ret);
			}

			ret = 0;
			init_async_child(&child_ctx, pid);
		} else {
			ret = run_and_or_list(ctx, list->and_or_list);
			if (ret < 0) {
				return ret;
			}
		}

		if (ret >= 0) {
			state->last_status = ret;
		}
	}
	return ret;
}

static void show_job(struct lsh_job *job, struct lsh_job *current,
		struct lsh_job *previous, bool r) {
	char curprev = ' ';
	char *cmd;

	if (job == current) {
		curprev = '+';
	} else if (job == previous) {
		curprev = '-';
	}
	cmd = job->node ? lsh_node_format(job->node) : strdup("");
	fprintf(stderr, "[%d] %c %s %s\n", job->job_id, curprev,
		job_state_str(job, r), cmd);
	free(cmd);
}

void lsh_destroy_terminated_jobs(struct lsh_state *state) {
	struct lsh_state_priv *priv = state_get_priv(state);

	struct lsh_job *current = job_by_id(state, "%+", false),
		*previous = job_by_id(state, "%-", false);
	bool r = rand() % 2 == 0;

	refresh_jobs_status(state);

	for (size_t i = 0; i < priv->jobs.len; ++i) {
		struct lsh_job *job = priv->jobs.data[i];

		int status = job_poll(job);

		if (state->options & LSH_OPT_NOTIFY && job->pending_notification) {
			show_job(job, current, previous, r);
			job->pending_notification = false;
		}

		if (status >= 0) {
			job_destroy(job);
			--i;
		}
	}

	fflush(stderr);
}

int lsh_run_program(struct lsh_state *state, struct lsh_program *prog) {
	struct lsh_context ctx = { .state = state };
	int ret = run_command_list_array(&ctx, &prog->body);
	run_pending_traps(state);
	return ret;
}

int lsh_run_word(struct lsh_state *state, struct lsh_word **word) {
	expand_tilde(state, word, false);

	struct lsh_context ctx = { .state = state };
	int last_status = state->last_status;
	int ret = run_word(&ctx, word);
	state->last_status = last_status;
	return ret;
}
