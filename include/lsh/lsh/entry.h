#ifndef LSH_PUBLIC_ENTRY_H
#define LSH_PUBLIC_ENTRY_H

#include <lsh/shell.h>
#include <stdbool.h>


char *lsh_get_ps1(struct lsh_state *state, int next_history_id);


char *lsh_get_ps2(struct lsh_state *state);


char *lsh_get_ps4(struct lsh_state *state);
void lsh_prompt_free(char *prompt);


bool lsh_populate_env(struct lsh_state *state, char **environ);


void lsh_source_profile(struct lsh_state *state);


void lsh_source_env(struct lsh_state *state);


bool lsh_run_exit_trap(struct lsh_state *state);

#endif
