#define _XOPEN_SOURCE 1 
#include <assert.h>
#include <lsh/parser.h>
#include <lsh/shell.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "builtin.h"
#include "lsh_getopt.h"
#include "shell/shell.h"
#include "shell/trap.h"

static const char trap_usage[] =
	"usage: trap <n> [condition...]\n"
	"       trap [action condition...]\n";

static const char *sig_names[] = {
	[SIGABRT] = "ABRT",
	[SIGALRM] = "ALRM",
	[SIGBUS] = "BUS",
	[SIGCHLD] = "CHLD",
	[SIGCONT] = "CONT",
	[SIGFPE] = "FPE",
	[SIGHUP] = "HUP",
	[SIGILL] = "ILL",
	[SIGINT] = "INT",
	[SIGKILL] = "KILL",
	[SIGPIPE] = "PIPE",
	[SIGQUIT] = "QUIT",
	[SIGSEGV] = "SEGV",
	[SIGSTOP] = "STOP",
	[SIGTERM] = "TERM",
	[SIGTSTP] = "TSTP",
	[SIGTTIN] = "TTIN",
	[SIGTTOU] = "TTOU",
	[SIGUSR1] = "USR1",
	[SIGUSR2] = "USR2",
	
	
#ifdef SIGPOLL
	[SIGPOLL] = "POLL",
#endif
	[SIGPROF] = "PROF",
	[SIGSYS] = "SYS",
	[SIGTRAP] = "TRAP",
	[SIGURG] = "URG",
	[SIGVTALRM] = "VTALRM",
	[SIGXCPU] = "XCPU",
	[SIGXFSZ] = "XFSZ",
};

static bool is_decimal_str(const char *str) {
	for (size_t i = 0; str[i] != '\0'; i++) {
		if (str[i] < '0' || str[i] > '9') {
			return false;
		}
	}
	return true;
}

static int parse_sig(const char *str) {
	if (strcmp(str, "0") == 0 || strcmp(str, "EXIT") == 0) {
		return 0;
	}

	
	
	if (strcmp(str, "1") == 0) {
		return SIGHUP;
	} else if (strcmp(str, "2") == 0) {
		return SIGINT;
	} else if (strcmp(str, "3") == 0) {
		return SIGQUIT;
	} else if (strcmp(str, "6") == 0) {
		return SIGABRT;
	} else if (strcmp(str, "9") == 0) {
		return SIGKILL;
	} else if (strcmp(str, "14") == 0) {
		return SIGALRM;
	} else if (strcmp(str, "15") == 0) {
		return SIGTERM;
	}

	for (size_t i = 0; i < sizeof(sig_names) / sizeof(sig_names[0]); i++) {
		if (sig_names[i] == NULL) {
			continue;
		}
		if (strcmp(str, sig_names[i]) == 0) {
			return (int)i;
		}
	}

	fprintf(stderr, "trap: failed to parse condition: %s\n", str);
	return -1;
}

static const char *sig_str(int sig) {
	if (sig == 0) {
		return "EXIT";
	}

	assert(sig > 0);
	assert((size_t)sig < sizeof(sig_names) / sizeof(sig_names[0]));
	assert(sig_names[sig] != NULL);
	return sig_names[sig];
}

static void print_traps(struct lsh_state *state) {
	struct lsh_state_priv *priv;
	struct lsh_trap *trap;
	char *cmd;

	priv = state_get_priv(state);
	trap = priv->traps;
	while (trap != NULL) {
		printf("trap -- ");
		switch (trap->action) {
		case LSH_TRAP_DEFAULT:
			printf("-");
			break;
		case LSH_TRAP_IGNORE:
			printf("''");
			break;
		case LSH_TRAP_CATCH:
			cmd = lsh_node_format(&trap->program->node);
			print_escaped(cmd);
			free(cmd);
			break;
		}
		printf(" %s\n", sig_str(trap->sig));
		trap = trap->next;
	}
}

int builtin_trap(struct lsh_state *state, int argc, char *argv[]) {
	const char *action_str;
	enum lsh_trap_action action;
	struct lsh_program *program;
	struct lsh_program *trap_program;
	struct lsh_parser *parser;
	struct lsh_position err_pos;
	const char *err_msg;
	int sig;
	int i;

	_lsh_optind = 0;
	if (_lsh_getopt(argc, argv, ":") != -1) {
		fprintf(stderr, "trap: unknown option -- %c\n", _lsh_optopt);
		fprintf(stderr, trap_usage);
		return 1;
	}
	if (_lsh_optind == argc) {
		print_traps(state);
		return 0;
	}

	if (is_decimal_str(argv[_lsh_optind])) {
		action_str = "-";
	} else {
		action_str = argv[_lsh_optind];
		_lsh_optind++;
	}

	program = NULL;
	if (action_str[0] == '\0') {
		action = LSH_TRAP_IGNORE;
	} else if (strcmp(action_str, "-") == 0) {
		action = LSH_TRAP_DEFAULT;
	} else {
		action = LSH_TRAP_CATCH;

		parser = lsh_parser_with_data(action_str, strlen(action_str));
		if (parser == NULL) {
			return 1;
		}
		program = lsh_parse_program(parser);

		err_msg = lsh_parser_error(parser, &err_pos);
		if (err_msg != NULL) {
			fprintf(stderr, "trap: %d:%d: %s\n",
				err_pos.line, err_pos.column, err_msg);
			lsh_parser_destroy(parser);
			lsh_program_destroy(program);
			return 1;
		}
		lsh_parser_destroy(parser);
	}

	for (i = _lsh_optind; i < argc; i++) {
		sig = parse_sig(argv[i]);
		if (sig < 0) {
			lsh_program_destroy(program);
			return 1;
		}
		if (sig == SIGKILL || sig == SIGSTOP) {
			fprintf(stderr, "trap: setting a trap for SIGKILL or SIGSTOP "
				"produces undefined results\n");
			lsh_program_destroy(program);
			return 1;
		}

		trap_program = program;
		if (program != NULL && i + 1 < argc) {
			trap_program = lsh_program_copy(program);
		} else {
			program = NULL;
		}
		if (!set_trap(state, sig, action, trap_program)) {
			lsh_program_destroy(trap_program);
			lsh_program_destroy(program);
			return 1;
		}
	}

	lsh_program_destroy(program);
	return 0;
}
