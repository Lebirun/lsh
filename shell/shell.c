#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <lsh/hashtable.h>
#include <lsh/parser.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "shell/job.h"
#include "shell/shell.h"
#include "shell/process.h"

void function_destroy(struct lsh_function *fn) {
	if (!fn) {
		return;
	}
	lsh_command_destroy(fn->body);
	free(fn);
}

struct lsh_state *lsh_state_create(void) {
	struct lsh_state_priv *priv;
	struct lsh_state *state;

	priv = calloc(1, sizeof(*priv));
	if (priv == NULL) {
		return NULL;
	}

	priv->term_fd = STDIN_FILENO;

	state = &priv->pub;
	state->exit = -1;

	state->frame = &priv->initial_frame.pub;

	return state;
}

static const char *get_alias_func(const char *name, void *data) {
	struct lsh_state *state = data;
	struct lsh_state_priv *priv = state_get_priv(state);
	return lsh_hashtable_get(&priv->aliases, name);
}

void lsh_state_set_parser_alias_func(
		struct lsh_state *state, struct lsh_parser *parser) {
	lsh_parser_set_alias_func(parser, get_alias_func, state);
}

static void state_string_finish_iterator(const char *key, void *value,
		void *user_data) {
	(void)key;
	(void)user_data;
	free(value);
}

static void variable_destroy(struct lsh_variable *var) {
	if (!var) {
		return;
	}
	free(var);
}

static struct lsh_variable *variable_create(const char *value,
		uint32_t attribs) {
	struct lsh_variable *var;
	size_t value_len;

	value_len = strlen(value);
	var = malloc(sizeof(*var) + value_len + 1);
	if (var == NULL) {
		return NULL;
	}
	var->attribs = attribs;
	memcpy(var->value, value, value_len + 1);
	return var;
}

static void state_var_finish_iterator(const char *key, void *value,
		void *user_data) {
	(void)key;
	(void)user_data;
	variable_destroy((struct lsh_variable *)value);
}

static void state_fn_finish_iterator(const char *key, void *value, void *_) {
	(void)key;
	(void)_;
	function_destroy((struct lsh_function *)value);
}

static void call_frame_contents_destroy(struct lsh_call_frame *frame) {
	struct lsh_call_frame_priv *priv;
	int i;

	priv = call_frame_get_priv(frame);
	if (!priv->owns_argv) {
		frame->argv = NULL;
		frame->argc = 0;
		return;
	}
	for (i = 0; i < frame->argc; ++i) {
		free(frame->argv[i]);
	}
	free(frame->argv);
}

static void call_frame_destroy(struct lsh_call_frame *frame) {
	call_frame_contents_destroy(frame);
	free(frame);
}

void lsh_state_destroy(struct lsh_state *state) {
	struct lsh_state_priv *priv;
	struct lsh_call_frame *frame;
	struct lsh_call_frame *prev;
	struct lsh_trap *trap;
	struct lsh_trap *next_trap;

	priv = state_get_priv(state);
	if (priv->job_control) {
		broadcast_sighup_to_jobs(state);
	}
	lsh_hashtable_for_each(&priv->variables, state_var_finish_iterator, NULL);
	lsh_hashtable_finish(&priv->variables);
	lsh_hashtable_for_each(&priv->functions, state_fn_finish_iterator, NULL);
	lsh_hashtable_finish(&priv->functions);
	lsh_hashtable_for_each(&priv->aliases,
		state_string_finish_iterator, NULL);
	lsh_hashtable_finish(&priv->aliases);
	while (priv->jobs.len > 0) {
		job_destroy(priv->jobs.data[priv->jobs.len - 1]);
	}
	lsh_array_finish(&priv->jobs);
	while (priv->processes.len > 0) {
		process_destroy(priv->processes.data[priv->processes.len - 1]);
	}
	lsh_array_finish(&priv->processes);
	frame = state->frame;
	while (frame) {
		prev = frame->prev;
		if (frame == &priv->initial_frame.pub) {
			call_frame_contents_destroy(frame);
		} else {
			call_frame_destroy(frame);
		}
		frame = prev;
	}
	trap = priv->traps;
	while (trap != NULL) {
		next_trap = trap->next;
		lsh_program_destroy(trap->program);
		free(trap);
		trap = next_trap;
	}
	free(state);
}

struct lsh_state_priv *state_get_priv(struct lsh_state *state) {
	return (struct lsh_state_priv *)state;
}

void lsh_env_set(struct lsh_state *state,
		const char *key, const char *value, uint32_t attribs) {
	struct lsh_state_priv *priv = state_get_priv(state);
	struct lsh_variable *var;
	struct lsh_variable *new_var;
	struct lsh_variable *old_var;
	size_t old_len;
	size_t new_len;

	var = lsh_hashtable_get(&priv->variables, key);
	if (var) {
		new_len = strlen(value);
		old_len = strlen(var->value);
		if (value == var->value || new_len == old_len) {
			memcpy(var->value, value, new_len + 1);
			var->attribs = attribs;
			return;
		}
		new_var = variable_create(value, attribs);
		if (new_var == NULL) {
			return;
		}
		old_var = lsh_hashtable_set(&priv->variables, key, new_var);
		variable_destroy(old_var);
		return;
	}

	new_var = variable_create(value, attribs);
	if (new_var == NULL) {
		return;
	}
	lsh_hashtable_set(&priv->variables, key, new_var);
	if (lsh_hashtable_get(&priv->variables, key) != new_var) {
		variable_destroy(new_var);
		return;
	}
}

void lsh_env_unset(struct lsh_state *state, const char *key) {
	struct lsh_state_priv *priv = state_get_priv(state);

	variable_destroy(lsh_hashtable_del(&priv->variables, key));
}

const char *__attribute__((section(".text.hot.user"))) lsh_env_get(
		struct lsh_state *state,
		const char *key, uint32_t *attribs) {
	struct lsh_state_priv *priv;
	struct lsh_variable *var;

	priv = state_get_priv(state);
	var = lsh_hashtable_get(&priv->variables, key);
	if (var && attribs) {
		*attribs = var->attribs;
	}
	return var ? var->value : NULL;
}

struct lsh_call_frame_priv *call_frame_get_priv(struct lsh_call_frame *frame) {
	return (struct lsh_call_frame_priv *)frame;
}

bool push_frame(struct lsh_state *state, int argc, char **argv) {
	struct lsh_call_frame_priv *next;

	next = calloc(1, sizeof(*next));
	if (next == NULL) {
		return false;
	}
	next->pub.argc = argc;
	next->pub.argv = argv;
	next->owns_argv = true;
	next->pub.prev = state->frame;
	state->frame = &next->pub;
	return true;
}

void pop_frame(struct lsh_state *state) {
	struct lsh_call_frame *frame;

	frame = state->frame;
	assert(frame->prev != NULL);
	state->frame = frame->prev;
	call_frame_destroy(frame);
}
