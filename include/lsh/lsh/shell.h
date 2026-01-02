#ifndef MRSH_SHELL_H
#define MRSH_SHELL_H

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

#include <lsh/arithm.h>
#include <lsh/ast.h>
#include <lsh/hashtable.h>

enum mrsh_option {
	MRSH_OPT_ALLEXPORT = 1 << 0,
	MRSH_OPT_NOTIFY = 1 << 1,
	MRSH_OPT_NOCLOBBER = 1 << 2,
	MRSH_OPT_ERREXIT = 1 << 3,
	MRSH_OPT_NOGLOB = 1 << 4,
	MRSH_OPT_PRELOOKUP = 1 << 5,
	MRSH_OPT_MONITOR = 1 << 6,
	MRSH_OPT_NOEXEC = 1 << 7,
	MRSH_OPT_IGNOREEOF = 1 << 8,
	MRSH_OPT_NOLOG = 1 << 9,
	MRSH_OPT_VI = 1 << 10,
	MRSH_OPT_NOUNSET = 1 << 11,
	MRSH_OPT_VERBOSE = 1 << 12,
	MRSH_OPT_XTRACE = 1 << 13,
};

enum mrsh_variable_attrib {
	MRSH_VAR_ATTRIB_NONE = 0,
	MRSH_VAR_ATTRIB_EXPORT = 1 << 0,
	MRSH_VAR_ATTRIB_READONLY = 1 << 1,
};

struct mrsh_call_frame {
	char **argv;
	int argc;
	struct mrsh_call_frame *prev;
};

struct mrsh_state {
	int exit;
	uint32_t options;
	struct mrsh_call_frame *frame;
	bool interactive;
	int last_status;
};

struct mrsh_parser;

struct mrsh_state *mrsh_state_create(void);
void mrsh_state_destroy(struct mrsh_state *state);
void mrsh_state_set_parser_alias_func(
		struct mrsh_state *state, struct mrsh_parser *parser);
void mrsh_env_set(struct mrsh_state *state,
	const char *key, const char *value, uint32_t attribs);
void mrsh_env_unset(struct mrsh_state *state, const char *key);
const char *mrsh_env_get(struct mrsh_state *state,
	const char *key, uint32_t *attribs);
int mrsh_run_program(struct mrsh_state *state, struct mrsh_program *prog);
int mrsh_run_word(struct mrsh_state *state, struct mrsh_word **word);
bool mrsh_run_arithm_expr(struct mrsh_state *state,
	struct mrsh_arithm_expr *expr, long *result);

bool mrsh_set_job_control(struct mrsh_state *state, bool enabled);

void mrsh_destroy_terminated_jobs(struct mrsh_state *state);

#endif
