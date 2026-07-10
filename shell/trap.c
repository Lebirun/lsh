#define _POSIX_C_SOURCE 1
#include <assert.h>
#include <signal.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "shell/shell.h"
#include "shell/trap.h"

static const int ignored_job_control_sigs[] = {
	SIGINT,
	SIGQUIT,
	SIGTSTP,
	SIGTTIN,
	SIGTTOU,
};
static const size_t ignored_job_control_sigs_len =
	sizeof(ignored_job_control_sigs) / sizeof(ignored_job_control_sigs[0]);

#define PENDING_WORD_BITS ((int)(sizeof(sig_atomic_t) * 8))

static volatile sig_atomic_t pending_sigs[
	(MRSH_NSIG + PENDING_WORD_BITS - 1) / PENDING_WORD_BITS];

static struct mrsh_trap *find_trap(struct mrsh_state_priv *priv, int sig) {
	struct mrsh_trap *trap;

	trap = priv->traps;
	while (trap != NULL) {
		if (trap->sig == sig) {
			return trap;
		}
		trap = trap->next;
	}
	return NULL;
}

static struct mrsh_trap *add_trap(struct mrsh_state_priv *priv, int sig) {
	struct mrsh_trap **link;
	struct mrsh_trap *trap;

	trap = malloc(sizeof(*trap));
	if (trap == NULL) {
		return NULL;
	}
	link = &priv->traps;
	while (*link != NULL && (*link)->sig < sig) {
		link = &(*link)->next;
	}
	trap->next = *link;
	*link = trap;
	trap->program = NULL;
	trap->sig = sig;
	trap->action = MRSH_TRAP_DEFAULT;
	return trap;
}

static void remove_trap(struct mrsh_state_priv *priv, int sig) {
	struct mrsh_trap **link;
	struct mrsh_trap *trap;

	link = &priv->traps;
	while (*link != NULL && (*link)->sig != sig) {
		link = &(*link)->next;
	}
	if (*link == NULL) {
		return;
	}
	trap = *link;
	*link = trap->next;
	mrsh_program_destroy(trap->program);
	free(trap);
}

static void set_pending_signal(int sig) {
	unsigned int bit;

	bit = (unsigned int)sig % PENDING_WORD_BITS;
	pending_sigs[sig / PENDING_WORD_BITS] |=
		(sig_atomic_t)((uint64_t)1 << bit);
}

static bool take_pending_signal(int sig) {
	volatile sig_atomic_t *word;
	sig_atomic_t mask;
	unsigned int bit;

	bit = (unsigned int)sig % PENDING_WORD_BITS;
	word = &pending_sigs[sig / PENDING_WORD_BITS];
	mask = (sig_atomic_t)((uint64_t)1 << bit);
	if (!(*word & mask)) {
		return false;
	}
	*word &= ~mask;
	return true;
}

static void handle_signal(int sig) {
	assert(sig >= 0);
	assert(sig < MRSH_NSIG);
	set_pending_signal(sig);
}

bool set_trap(struct mrsh_state *state, int sig, enum mrsh_trap_action action,
		struct mrsh_program *program) {
	struct mrsh_state_priv *priv;
	struct mrsh_trap *trap;
	struct sigaction sa;
	size_t i;

	priv = state_get_priv(state);
	assert(action == MRSH_TRAP_CATCH || program == NULL);
	trap = find_trap(priv, sig);

	if (sig != 0) {
		if (trap == NULL && !state->interactive) {
			if (sigaction(sig, NULL, &sa) != 0) {
				perror("failed to get current signal action: sigaction");
				return false;
			}
			if (sa.sa_handler == SIG_IGN) {
				fprintf(stderr, "cannot trap signal %d: "
					"ignored on non-interactive shell entry\n", sig);
				return false;
			}
		}

		if (action == MRSH_TRAP_DEFAULT && priv->job_control) {
			for (i = 0; i < ignored_job_control_sigs_len; i++) {
				if (sig == ignored_job_control_sigs[i]) {
					action = MRSH_TRAP_IGNORE;
					break;
				}
			}
		}

		memset(&sa, 0, sizeof(sa));
		switch (action) {
		case MRSH_TRAP_DEFAULT:
			sa.sa_handler = SIG_DFL;
			break;
		case MRSH_TRAP_IGNORE:
			sa.sa_handler = SIG_IGN;
			break;
		case MRSH_TRAP_CATCH:
			sa.sa_handler = handle_signal;
			break;
		}

		if (sigaction(sig, &sa, NULL) < 0) {
			perror("failed to set signal action: sigaction");
			return false;
		}
	}

	if (trap == NULL) {
		trap = add_trap(priv, sig);
		if (trap == NULL) {
			return false;
		}
	}
	trap->action = action;
	mrsh_program_destroy(trap->program);
	trap->program = program;

	return true;
}

bool set_job_control_traps(struct mrsh_state *state, bool enabled) {
	struct mrsh_state_priv *priv;
	struct sigaction sa;
	int sig;
	size_t i;

	priv = state_get_priv(state);
	for (i = 0; i < ignored_job_control_sigs_len; i++) {
		sig = ignored_job_control_sigs[i];
		memset(&sa, 0, sizeof(sa));
		if (enabled) {
			sa.sa_handler = SIG_IGN;
		} else {
			sa.sa_handler = SIG_DFL;
		}
		if (sigaction(sig, &sa, NULL) < 0) {
			perror("sigaction");
			return false;
		}

		remove_trap(priv, sig);
	}
	return true;
}

bool reset_caught_traps(struct mrsh_state *state) {
	struct mrsh_state_priv *priv;
	struct mrsh_trap *trap;

	priv = state_get_priv(state);
	trap = priv->traps;
	while (trap != NULL) {
		if (trap->action != MRSH_TRAP_IGNORE) {
			if (!set_trap(state, trap->sig, MRSH_TRAP_DEFAULT, NULL)) {
				return false;
			}
		}
		trap = trap->next;
	}

	return true;
}

bool run_pending_traps(struct mrsh_state *state) {
	static bool in_trap = false;
	struct mrsh_state_priv *priv;
	struct mrsh_trap *trap;
	int last_status;
	int ret;
	int sig;

	if (in_trap) {
		return true;
	}
	in_trap = true;
	priv = state_get_priv(state);
	last_status = state->last_status;

	for (sig = 0; sig < MRSH_NSIG; sig++) {
		while (take_pending_signal(sig)) {
			trap = find_trap(priv, sig);
			if (trap == NULL || trap->action != MRSH_TRAP_CATCH ||
					trap->program == NULL) {
				continue;
			}

			ret = mrsh_run_program(state, trap->program);
			if (ret < 0) {
				in_trap = false;
				return false;
			}

			state->last_status = last_status;
		}
	}

	in_trap = false;
	return true;
}

bool run_exit_trap(struct mrsh_state *state) {
	set_pending_signal(0);
	return run_pending_traps(state);
}
