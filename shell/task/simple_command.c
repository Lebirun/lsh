#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <lsh/ast.h>
#include <lsh/builtin.h>
#include <lsh/entry.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
#include "shell/shell.h"
#include "shell/path.h"
#include "shell/redir.h"
#include "shell/word.h"
#include "shell/task.h"

static void populate_env_iterator(const char *key, void *_var, void *_) {
	(void)_;
	struct mrsh_variable *var = _var;
	if ((var->attribs & MRSH_VAR_ATTRIB_EXPORT)) {
		setenv(key, var->value, 1);
	}
}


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

static int wait_foreground_pid(pid_t pid) {
	int stat;
	pid_t ret;

	for (;;) {
		ret = waitpid(pid, &stat, 0);
		if (ret < 0) {
			if (errno == EINTR) {
				continue;
			}
			fprintf(stderr, "waitpid(%d): %s\n", pid, strerror(errno));
			return TASK_STATUS_ERROR;
		}
		if (ret == pid) {
			break;
		}
	}

	if (WIFEXITED(stat)) {
		return WEXITSTATUS(stat);
	}
	if (WIFSIGNALED(stat)) {
		return 129;
	}
	return TASK_STATUS_ERROR;
}

static int run_process(struct mrsh_context *ctx, struct mrsh_simple_command *sc,
		char **argv) {
	struct mrsh_state *state = ctx->state;
	struct mrsh_state_priv *priv = state_get_priv(state);
	char *path;
	pid_t pid;
	struct mrsh_process *process;
	int ret;

	
	assert(ctx->job != NULL || !(state->options & MRSH_OPT_MONITOR));

	path = expand_path(ctx->state, argv[0], true, false);
	if (!path) {
		fprintf(stderr, "%s: not found\n", argv[0]);
		return 127;
	}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		free(path);
		return TASK_STATUS_ERROR;
	} else if (pid == 0) {
		priv->child = true;
		init_child(ctx, getpid());
		if (state->options & MRSH_OPT_MONITOR) {
			init_job_child_process(state);
		} else {
			set_job_control_traps(state, false);
		}

		for (size_t i = 0; i < sc->assignments.len; ++i) {
			struct mrsh_assignment *assign = sc->assignments.data[i];
			uint32_t prev_attribs;
			if (mrsh_env_get(state, assign->name, &prev_attribs)
					&& (prev_attribs & MRSH_VAR_ATTRIB_READONLY)) {
				fprintf(stderr, "cannot modify readonly variable %s\n",
						assign->name);
				exit(1);
			}
			char *value = mrsh_word_str(assign->value);
			setenv(assign->name, value, true);
			free(value);
		}

		mrsh_hashtable_for_each(&priv->variables,
			populate_env_iterator, NULL);

		for (size_t i = 0; i < sc->io_redirects.len; ++i) {
			struct mrsh_io_redirect *redir = sc->io_redirects.data[i];

			int redir_fd;
			int fd = process_redir(redir, &redir_fd);
			if (fd < 0) {
				exit(1);
			}

			if (fd == redir_fd) {
				continue;
			}

			int ret = dup2(fd, redir_fd);
			if (ret < 0) {
				fprintf(stderr, "cannot duplicate file descriptor: %s\n",
					strerror(errno));
				exit(1);
			}
		}

		execv(path, argv);

		
		fprintf(stderr, "%s: %s\n", argv[0], strerror(errno));
		exit(127);
	}

	free(path);

	if (!(state->options & MRSH_OPT_MONITOR)) {
		return wait_foreground_pid(pid);
	}

	process = init_child(ctx, pid);
	ret = job_wait_process(process);
	return ret;
}

struct saved_fd {
	int dup_fd;
	int redir_fd;
};

static bool dup_and_save_fd(int fd, int redir_fd, struct saved_fd *saved) {
	saved->redir_fd = redir_fd;
	saved->dup_fd = -1;

	if (fd == redir_fd) {
		return true;
	}

	saved->dup_fd = dup(redir_fd);
	if (saved->dup_fd < 0) {
		fprintf(stderr, "failed to duplicate file descriptor: %s\n",
			strerror(errno));
		return false;
	}

	if (dup2(fd, redir_fd) < 0) {
		fprintf(stderr, "failed to duplicate file descriptor: %s\n",
			strerror(errno));
		return false;
	}

	return true;
}

static int run_builtin(struct mrsh_context *ctx, struct mrsh_simple_command *sc,
		int argc, char **argv) {
	
	
	struct saved_fd fds[sc->io_redirects.len + 1];
	for (size_t i = 0; i < sizeof(fds) / sizeof(fds[0]); ++i) {
		fds[i].dup_fd = fds[i].redir_fd = -1;
	}

	for (size_t i = 0; i < sc->io_redirects.len; ++i) {
		struct mrsh_io_redirect *redir = sc->io_redirects.data[i];
		struct saved_fd *saved = &fds[i];

		int redir_fd;
		int fd = process_redir(redir, &redir_fd);
		if (fd < 0) {
			return TASK_STATUS_ERROR;
		}

		if (!dup_and_save_fd(fd, redir_fd, saved)) {
			return TASK_STATUS_ERROR;
		}
	}

	

	int ret = mrsh_run_builtin(ctx->state, argc, argv);

	
	
	fflush(stdout);
	fflush(stderr);

	
	for (size_t i = 0; i < sizeof(fds) / sizeof(fds[0]); ++i) {
		if (fds[i].dup_fd < 0) {
			continue;
		}

		if (dup2(fds[i].dup_fd, fds[i].redir_fd) < 0) {
			fprintf(stderr, "failed to duplicate file descriptor: %s\n",
				strerror(errno));
			return TASK_STATUS_ERROR;
		}
		close(fds[i].dup_fd);
	}

	return ret;
}

static int run_assignments(struct mrsh_context *ctx, struct mrsh_array *assignments) {
	for (size_t i = 0; i < assignments->len; ++i) {
		struct mrsh_assignment *assign = assignments->data[i];
		char *new_value = mrsh_word_str(assign->value);
		uint32_t attribs = MRSH_VAR_ATTRIB_NONE;
		if ((ctx->state->options & MRSH_OPT_ALLEXPORT)) {
			attribs = MRSH_VAR_ATTRIB_EXPORT;
		}
		uint32_t prev_attribs = 0;
		if (mrsh_env_get(ctx->state, assign->name, &prev_attribs) != NULL
				&& (prev_attribs & MRSH_VAR_ATTRIB_READONLY)) {
			free(new_value);
			fprintf(stderr, "cannot modify readonly variable %s\n",
				assign->name);
			return TASK_STATUS_ERROR;
		}
		mrsh_env_set(ctx->state, assign->name, new_value, attribs);
		free(new_value);
	}

	return 0;
}

static int expand_assignments(struct mrsh_context *ctx,
		struct mrsh_array *assignments) {
	for (size_t i = 0; i < assignments->len; ++i) {
		struct mrsh_assignment *assign = assignments->data[i];
		expand_tilde(ctx->state, &assign->value, true);
		int ret = run_word(ctx, &assign->value);
		if (ret < 0) {
			return ret;
		}
	}
	return 0;
}

static struct mrsh_simple_command *copy_simple_command(
		const struct mrsh_simple_command *sc) {
	struct mrsh_command *cmd = mrsh_command_copy(&sc->command);
	return mrsh_command_get_simple_command(cmd);
}

int run_simple_command(struct mrsh_context *ctx, struct mrsh_simple_command *sc) {
	struct mrsh_state *state = ctx->state;
	struct mrsh_state_priv *priv = state_get_priv(state);
	struct mrsh_array assignments;
	struct mrsh_array args;
	struct mrsh_word *arg;
	struct mrsh_assignment *assign;
	struct mrsh_io_redirect *redir;
	struct mrsh_word **line_word_ptr;
	char **argv;
	int argc;
	const char *argv_0;
	char *ps4;
	const struct mrsh_function *fn_def;
	struct mrsh_command *body;
	int ret;
	size_t i;
	size_t j;

	if (sc->name == NULL) {
		
		
		memset(&assignments, 0, sizeof(assignments));
		mrsh_array_reserve(&assignments, sc->assignments.len);
		for (i = 0; i < sc->assignments.len; ++i) {
			assign = sc->assignments.data[i];
			mrsh_array_add(&assignments, mrsh_assignment_copy(assign));
		}

		ret = expand_assignments(ctx, &assignments);
		if (ret >= 0) {
			ret = run_assignments(ctx, &assignments);
		}

		for (i = 0; i < assignments.len; ++i) {
			assign = assignments.data[i];
			mrsh_assignment_destroy(assign);
		}
		mrsh_array_finish(&assignments);

		if (ret < 0) {
			return ret;
		}
		return 0;
	}

	
	
	sc = copy_simple_command(sc);

	memset(&args, 0, sizeof(args));
	ret = expand_word(ctx, sc->name, &args);
	if (ret < 0) {
		goto cleanup;
	}
	for (i = 0; i < sc->arguments.len; ++i) {
		arg = sc->arguments.data[i];
		ret = expand_word(ctx, arg, &args);
		if (ret < 0) {
			goto cleanup;
		}
	}
	assert(args.len > 0);
	mrsh_array_add(&args, NULL);

	ret = expand_assignments(ctx, &sc->assignments);
	if (ret < 0) {
		goto cleanup;
	}

	for (i = 0; i < sc->io_redirects.len; ++i) {
		redir = sc->io_redirects.data[i];
		expand_tilde(state, &redir->name, false);
		ret = run_word(ctx, &redir->name);
		if (ret < 0) {
			goto cleanup;
		}
		for (j = 0; j < redir->here_document.len; ++j) {
			line_word_ptr = (struct mrsh_word **)&redir->here_document.data[j];
			expand_tilde(state, line_word_ptr, false);
			ret = run_word(ctx, line_word_ptr);
			if (ret < 0) {
				goto cleanup;
			}
		}
	}

	argv = (char **)args.data;
	argc = args.len - 1;
	argv_0 = argv[0];

	if ((state->options & MRSH_OPT_XTRACE)) {
		ps4 = mrsh_get_ps4(state);
		fprintf(stderr, "%s", ps4);
		for (i = 0; i < (size_t)argc; ++i) {
			fprintf(stderr, "%s%s", i > 0 ? " " : "", argv[i]);
		}
		fprintf(stderr, "\n");
		mrsh_prompt_free(ps4);
	}

	ret = -1;
	fn_def = mrsh_hashtable_get(&priv->functions, argv_0);
	if (fn_def != NULL) {
		push_frame(state, argc, (const char **)argv);
		
		
		body = mrsh_command_copy(fn_def->body);
		ret = run_command(ctx, body);
		mrsh_command_destroy(body);
		pop_frame(state);
	} else if (mrsh_has_builtin(argv_0)) {
		ret = run_builtin(ctx, sc, argc, argv);
	} else {
		ret = run_process(ctx, sc, argv);
	}

cleanup:
	mrsh_command_destroy(&sc->command);
	for (i = 0; i < args.len; ++i) {
		free(args.data[i]);
	}
	mrsh_array_finish(&args);
	return ret;
}
