#include <assert.h>
#include <lsh/builtin.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "builtin.h"
#include "shell/shell.h"

struct builtin {
	const char *name;
	mrsh_builtin_func func;
	bool special;
	const char *synopsis;
};

static int builtin_help(struct mrsh_state *state, int argc, char *argv[]);

static const struct builtin builtins[] = {
	{ ".", builtin_dot, true, "path" },
	{ ":", builtin_colon, true, "[argument ...]" },
	{ "alias", builtin_alias, false, "[name[=value] ...]" },
	{ "bg", builtin_bg, false, "[job_id ...]" },
	{ "break", builtin_break, true, "[n]" },
	{ "cd", builtin_cd, false, "[-L|-P] [-|directory]" },
	{ "command", builtin_command, false, "[-p] [-v|-V] name [argument ...]" },
	{ "continue", builtin_break, true, "[n]" },
	{ "eval", builtin_eval, true, "argument ..." },
	{ "exec", builtin_exec, true, "[command [argument ...]]" },
	{ "exit", builtin_exit, true, "[status]" },
	{ "export", builtin_export, true, "[-p] [name[=value] ...]" },
	{ "false", builtin_false, false, "" },
	{ "fg", builtin_fg, false, "[job_id]" },
	{ "getopts", builtin_getopts, false, "optstring name [argument ...]" },
	{ "hash", builtin_hash, false, "[-r | utility ...]" },
	{ "help", builtin_help, false, "[builtin ...]" },
	{ "jobs", builtin_jobs, false, "[-l|-p] [job_id ...]" },
	{ "pwd", builtin_pwd, false, "[-L|-P]" },
	{ "read", builtin_read, false, "[-r] name ..." },
	{ "readonly", builtin_export, true, "[-p] [name[=value] ...]" },
	{ "return", builtin_return, true, "[status]" },
	{ "set", builtin_set, true, "[options] [--] [argument ...]" },
	{ "shift", builtin_shift, true, "[n]" },
	{ "times", builtin_times, true, "" },
	{ "trap", builtin_trap, true, "[action condition ...]" },
	{ "true", builtin_true, false, "" },
	{ "type", builtin_type, false, "name ..." },
	{ "ulimit", builtin_ulimit, false, "[-f] [blocks]" },
	{ "umask", builtin_umask, false, "[-S] [mask]" },
	{ "unalias", builtin_unalias, false, "-a | name ..." },
	{ "unset", builtin_unset, true, "[-f|-v] name ..." },
	{ "wait", builtin_wait, false, "[pid|job_id ...]" },
};


static const char *const unspecified_names[] = {
	"alloc", "autoload", "bind", "bindkey", "builtin", "bye", "caller", "cap",
	"chdir", "clone", "comparguments", "compcall", "compctl", "compdescribe",
	"compfiles", "compgen", "compgroups", "complete", "compquote", "comptags",
	"comptry", "compvalues", "declare", "dirs", "disable", "disown", "dosh",
	"echotc", "echoti", "hist", "history", "let", "local", "login",
	"logout", "map", "mapfile", "popd", "print", "pushd", "readarray", "repeat",
	"savehistory", "shopt", "source", "stop", "suspend", "typeset", "whence"
};

static const struct builtin unspecified = {
	.name = "unspecified",
	.func = builtin_unspecified,
	.special = false,
};

static int builtin_compare(const void *_a, const void *_b) {
	const struct builtin *a = _a, *b = _b;
	return strcmp(a->name, b->name);
}

static int unspecified_compare(const void *_a, const void *_b) {
	const char *a = _a;
	const char *const *b = _b;
	return strcmp(a, *b);
}

static const struct builtin *get_implemented_builtin(const char *name) {
	struct builtin key = { .name = name };

	return bsearch(&key, builtins, sizeof(builtins) / sizeof(builtins[0]),
		sizeof(builtins[0]), builtin_compare);
}

static const struct builtin *get_builtin(const char *name) {
	const struct builtin *builtin = get_implemented_builtin(name);

	if (builtin != NULL) {
		return builtin;
	}
	if (bsearch(name, unspecified_names,
			sizeof(unspecified_names) / sizeof(unspecified_names[0]),
			sizeof(unspecified_names[0]), unspecified_compare)) {
		return &unspecified;
	}
	return NULL;
}

static int builtin_help(struct mrsh_state *state, int argc, char *argv[]) {
	const struct builtin *builtin;
	size_t count = sizeof(builtins) / sizeof(builtins[0]);
	size_t i;
	int arg;
	int status = 0;

	(void)state;
	if (argc == 1) {
		puts("Shell builtins (use help NAME for usage)");
		for (i = 0; i < count; ++i) {
			printf("%s%s", builtins[i].name,
				(i + 1) % 5 == 0 || i + 1 == count ? "\n" : "  ");
		}
		return 0;
	}

	for (arg = 1; arg < argc; ++arg) {
		builtin = get_implemented_builtin(argv[arg]);
		if (builtin == NULL) {
			fprintf(stderr, "help: no builtin named %s\n", argv[arg]);
			status = 1;
		} else if (builtin->synopsis[0] == '\0') {
			puts(builtin->name);
		} else {
			printf("%s %s\n", builtin->name, builtin->synopsis);
		}
	}
	return status;
}

bool mrsh_has_builtin(const char *name) {
	return get_builtin(name) != NULL;
}

bool mrsh_has_special_builtin(const char *name) {
	const struct builtin *builtin = get_builtin(name);
	return builtin != NULL && builtin->special;
}

int mrsh_run_builtin(struct mrsh_state *state, int argc, char *argv[]) {
	const struct builtin *builtin;

	assert(argc > 0);

	builtin = get_builtin(argv[0]);
	if (builtin == NULL) {
		return -1;
	}

	return builtin->func(state, argc, argv);
}

void print_escaped(const char *value) {
	const char safe[] = "@%+=:,./-";
	size_t i;
	for (i = 0; value[i] != '\0'; ++i) {
		if (!isalnum(value[i]) && !strchr(safe, value[i])) {
			break;
		}
	}
	if (value[i] == '\0' && i > 0) {
		printf("%s", value);
	} else {
		printf("'");
		for (size_t i = 0; value[i] != '\0'; ++i) {
			if (value[i] == '\'') {
				printf("'\"'\"'");
			} else {
				printf("%c", value[i]);
			}
		}
		printf("'");
	}
}

struct collect_iter {
	size_t len;
	uint32_t attribs;
	struct mrsh_collect_var *values;
};

static void collect_vars_iterator(const char *key, void *_var, void *data) {
	const struct mrsh_variable *var = _var;
	struct collect_iter *iter = data;
	if (iter->attribs != MRSH_VAR_ATTRIB_NONE
			&& !(var->attribs & iter->attribs)) {
		return;
	}
	iter->values[iter->len].key = key;
	iter->values[iter->len++].value = var->value;
}

static int varcmp(const void *p1, const void *p2) {
	const struct mrsh_collect_var *v1 = p1;
	const struct mrsh_collect_var *v2 = p2;
	return strcmp(v1->key, v2->key);
}

struct mrsh_collect_var *collect_vars(struct mrsh_state *state,
		uint32_t attribs, size_t *count) {
	struct mrsh_state_priv *priv;
	struct collect_iter iter;

	priv = state_get_priv(state);
	iter.len = 0;
	iter.attribs = attribs;
	iter.values = NULL;
	if (priv->variables.len > 0) {
		iter.values = malloc(priv->variables.len * sizeof(*iter.values));
		if (iter.values == NULL) {
			*count = 0;
			return NULL;
		}
	}
	mrsh_hashtable_for_each(&priv->variables, collect_vars_iterator, &iter);
	if (iter.len > 1) {
		qsort(iter.values, iter.len, sizeof(*iter.values), varcmp);
	}
	*count = iter.len;
	return iter.values;
}
