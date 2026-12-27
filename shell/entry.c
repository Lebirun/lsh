#define _XOPEN_SOURCE 700
#include <lsh/builtin.h>
#include <lsh/entry.h>
#include <lsh/shell.h>
#include <lsh/parser.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "builtin.h"
#include "parser.h"
#include "shell/path.h"
#include "shell/trap.h"

static char prompt_root[] = "# ";
static char prompt_user[] = "$ ";
static char prompt_continuation[] = "> ";
static char prompt_trace[] = "+ ";

static char *expand_str(struct lsh_state *state, const char *src) {
	struct lsh_parser *parser = lsh_parser_with_data(src, strlen(src));
	if (parser == NULL) {
		return NULL;
	}
	struct lsh_word *word = parameter_expansion_word(parser);
	if (word == NULL) {
		struct lsh_position err_pos;
		const char *err_msg = lsh_parser_error(parser, &err_pos);
		if (err_msg != NULL) {
			fprintf(stderr, "%d:%d: syntax error: %s\n",
				err_pos.line, err_pos.column, err_msg);
		} else {
			fprintf(stderr, "expand_str: unknown error\n");
		}
		lsh_parser_destroy(parser);
		return NULL;
	}
	lsh_parser_destroy(parser);
	lsh_run_word(state, &word);
	char *str = lsh_word_str(word);
	lsh_word_destroy(word);
	return str;
}

static char *__attribute__((section(".text.hot.user"))) expand_ps(
		struct lsh_state *state, const char *name) {
	const char *ps = lsh_env_get(state, name, NULL);
	if (ps == NULL) {
		return NULL;
	}
	char *str = expand_str(state, ps);
	if (str == NULL) {
		fprintf(stderr, "failed to expand '%s'\n", name);
		
	}
	return str;
}

char *__attribute__((section(".text.hot.user"))) lsh_get_ps1(
		struct lsh_state *state, int next_history_id) {
	char *str;

	(void)next_history_id;
	str = expand_ps(state, "PS1");
	if (str != NULL) {
		return str;
	}
	return getuid() ? prompt_user : prompt_root;
}

char *__attribute__((section(".text.hot.user"))) lsh_get_ps2(
		struct lsh_state *state) {
	char *str;

	str = expand_ps(state, "PS2");
	if (str != NULL) {
		return str;
	}
	return prompt_continuation;
}

char *__attribute__((section(".text.hot.user"))) lsh_get_ps4(
		struct lsh_state *state) {
	char *str;

	str = expand_ps(state, "PS4");
	if (str != NULL) {
		return str;
	}
	return prompt_trace;
}

void __attribute__((section(".text.hot.user"))) lsh_prompt_free(char *prompt) {
	if (prompt == prompt_root || prompt == prompt_user ||
			prompt == prompt_continuation || prompt == prompt_trace) {
		return;
	}
	free(prompt);
}

bool lsh_populate_env(struct lsh_state *state, char **environ) {
	char *eql;
	char *val;
	char saved;
	char *cwd;
	const char *pwd;
	char ppid_str[24];
	pid_t ppid;
	size_t i;

	for (i = 0; environ[i] != NULL; ++i) {
		eql = strchr(environ[i], '=');
		if (eql == NULL) {
			continue;
		}
		val = eql + 1;
		saved = *eql;
		*eql = '\0';
		lsh_env_set(state, environ[i], val, LSH_VAR_ATTRIB_EXPORT);
		*eql = saved;
	}

	lsh_env_set(state, "IFS", " \t\n", LSH_VAR_ATTRIB_NONE);

	ppid = getppid();
	snprintf(ppid_str, sizeof(ppid_str), "%d", ppid);
	lsh_env_set(state, "PPID", ppid_str, LSH_VAR_ATTRIB_NONE);

	pwd = lsh_env_get(state, "PWD", NULL);
	if (pwd == NULL) {
		cwd = current_working_dir();
		if (cwd == NULL) {
			perror("current_working_dir failed");
			return false;
		}
		lsh_env_set(state, "PWD", cwd,
				LSH_VAR_ATTRIB_EXPORT | LSH_VAR_ATTRIB_READONLY);
		free(cwd);
	} else {
		lsh_env_set(state, "PWD", pwd,
				LSH_VAR_ATTRIB_EXPORT | LSH_VAR_ATTRIB_READONLY);
	}

	lsh_env_set(state, "OPTIND", "1", LSH_VAR_ATTRIB_NONE);
	return true;
}

static int source_file(struct lsh_state *state, char *path) {
	char *env_argv[] = { ".", path };

	if (access(path, F_OK) == -1) {
		return errno;
	}
	lsh_run_builtin(state, sizeof(env_argv) / sizeof(env_argv[0]), env_argv);
	return 0;
}

static int source_home_file(struct lsh_state *state, const char *name) {
	const char *home;
	char *path;
	int n;
	int error;

	home = lsh_env_get(state, "HOME", NULL);
	if (home == NULL || home[0] != '/') {
		return ENOENT;
	}
	n = snprintf(NULL, 0, "%s/%s", home, name);
	if (n < 0) {
		perror("snprintf failed");
		return EINVAL;
	}
	path = malloc((size_t)n + 1);
	if (path == NULL) {
		perror("malloc failed");
		return ENOMEM;
	}
	snprintf(path, (size_t)n + 1, "%s/%s", home, name);
	error = source_file(state, path);
	free(path);
	return error;
}

void lsh_source_profile(struct lsh_state *state) {
	source_file(state, "/etc/profile");
	if (state->exit == -1) {
		source_home_file(state, ".profile");
	}
}

void lsh_source_env(struct lsh_state *state) {
	const char *env;
	char *path;
	int error;

	if (getuid() != geteuid() || getgid() != getegid()) {
		return;
	}
	env = lsh_env_get(state, "ENV", NULL);
	if (env == NULL) {
		error = source_home_file(state, ".lshrc");
		if (error == ENOENT || error == ENOTDIR) {
			source_file(state, "/etc/lsh/lshrc");
		}
		return;
	}
	path = expand_str(state, env);
	if (path == NULL || path[0] == '\0') {
		free(path);
		return;
	}
	if (path[0] != '/') {
		fprintf(stderr, "Error: $ENV is not an absolute path; "
				"this is undefined behavior.\n");
		fprintf(stderr, "Continuing without sourcing it.\n");
	} else {
		source_file(state, path);
	}
	free(path);
}

bool lsh_run_exit_trap(struct lsh_state *state) {
	return run_exit_trap(state);
}
