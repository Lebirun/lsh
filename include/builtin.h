#ifndef BUILTIN_H
#define BUILTIN_H

#include <lsh/builtin.h>

struct lsh_state;

typedef int (*lsh_builtin_func)(struct lsh_state *state,
	int argc, char *argv[]);

void print_escaped(const char *value);

int builtin_alias(struct lsh_state *state, int argc, char *argv[]);
int builtin_bg(struct lsh_state *state, int argc, char *argv[]);
int builtin_break(struct lsh_state *state, int argc, char *argv[]);
int builtin_cd(struct lsh_state *state, int argc, char *argv[]);
int builtin_command(struct lsh_state *state, int argc, char *argv[]);
int builtin_colon(struct lsh_state *state, int argc, char *argv[]);
int builtin_dot(struct lsh_state *state, int argc, char *argv[]);
int builtin_eval(struct lsh_state *state, int argc, char *argv[]);
int builtin_exec(struct lsh_state *state, int argc, char *argv[]);
int builtin_exit(struct lsh_state *state, int argc, char *argv[]);
int builtin_export(struct lsh_state *state, int argc, char *argv[]);
int builtin_false(struct lsh_state *state, int argc, char *argv[]);
int builtin_fg(struct lsh_state *state, int argc, char *argv[]);
int builtin_getopts(struct lsh_state *state, int argc, char *argv[]);
int builtin_hash(struct lsh_state *state, int argc, char *argv[]);
int builtin_jobs(struct lsh_state *state, int argc, char *argv[]);
int builtin_pwd(struct lsh_state *state, int argc, char *argv[]);
int builtin_read(struct lsh_state *state, int argc, char *argv[]);
int builtin_return(struct lsh_state *state, int argc, char *argv[]);
int builtin_set(struct lsh_state *state, int argc, char *argv[]);
int builtin_shift(struct lsh_state *state, int argc, char *argv[]);
int builtin_times(struct lsh_state *state, int argc, char *argv[]);
int builtin_trap(struct lsh_state *state, int argc, char *argv[]);
int builtin_true(struct lsh_state *state, int argc, char *argv[]);
int builtin_type(struct lsh_state *state, int argc, char *argv[]);
int builtin_ulimit(struct lsh_state *state, int argc, char *argv[]);
int builtin_umask(struct lsh_state *state, int argc, char *argv[]);
int builtin_unalias(struct lsh_state *state, int argc, char *argv[]);
int builtin_unset(struct lsh_state *state, int argc, char *argv[]);
int builtin_wait(struct lsh_state *state, int argc, char *argv[]);

int builtin_unspecified(struct lsh_state *state, int argc, char *argv[]);

const char *state_get_options(struct lsh_state *state);

struct lsh_collect_var {
	const char *key, *value;
};


struct lsh_collect_var *collect_vars(struct lsh_state *state,
	uint32_t attribs, size_t *count);

#endif
