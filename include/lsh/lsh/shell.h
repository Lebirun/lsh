#ifndef LSH_PUBLIC_SHELL_H
#define LSH_PUBLIC_SHELL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <lsh/arithm.h>
#include <lsh/ast.h>
#include <lsh/hashtable.h>

enum lsh_option {
	LSH_OPT_ALLEXPORT = 1 << 0,
	LSH_OPT_NOTIFY = 1 << 1,
	LSH_OPT_NOCLOBBER = 1 << 2,
	LSH_OPT_ERREXIT = 1 << 3,
	LSH_OPT_NOGLOB = 1 << 4,
	LSH_OPT_PRELOOKUP = 1 << 5,
	LSH_OPT_MONITOR = 1 << 6,
	LSH_OPT_NOEXEC = 1 << 7,
	LSH_OPT_IGNOREEOF = 1 << 8,
	LSH_OPT_NOLOG = 1 << 9,
	LSH_OPT_VI = 1 << 10,
	LSH_OPT_NOUNSET = 1 << 11,
	LSH_OPT_VERBOSE = 1 << 12,
	LSH_OPT_XTRACE = 1 << 13,
};

enum lsh_variable_attrib {
	LSH_VAR_ATTRIB_NONE = 0,
	LSH_VAR_ATTRIB_EXPORT = 1 << 0,
	LSH_VAR_ATTRIB_READONLY = 1 << 1,
};

struct lsh_call_frame {
	char **argv;
	int argc;
	struct lsh_call_frame *prev;
};

struct lsh_state {
	int exit;
	uint32_t options;
	struct lsh_call_frame *frame;
	bool interactive;
	int last_status;
};

struct lsh_parser;

struct lsh_state *lsh_state_create(void);
void lsh_state_destroy(struct lsh_state *state);
void lsh_state_set_parser_alias_func(
		struct lsh_state *state, struct lsh_parser *parser);
void lsh_env_set(struct lsh_state *state,
	const char *key, const char *value, uint32_t attribs);
void lsh_env_unset(struct lsh_state *state, const char *key);
const char *lsh_env_get(struct lsh_state *state,
	const char *key, uint32_t *attribs);
int lsh_run_program(struct lsh_state *state, struct lsh_program *prog);
int lsh_run_word(struct lsh_state *state, struct lsh_word **word);
bool lsh_run_arithm_expr(struct lsh_state *state,
	struct lsh_arithm_expr *expr, long *result);

bool lsh_set_job_control(struct lsh_state *state, bool enabled);

void lsh_destroy_terminated_jobs(struct lsh_state *state);

#endif
