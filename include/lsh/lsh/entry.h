#ifndef MRSH_ENTRY_H
#define MRSH_ENTRY_H

#include <lsh/shell.h>
#include <stdbool.h>


char *mrsh_get_ps1(struct mrsh_state *state, int next_history_id);


char *mrsh_get_ps2(struct mrsh_state *state);


char *mrsh_get_ps4(struct mrsh_state *state);
void mrsh_prompt_free(char *prompt);


bool mrsh_populate_env(struct mrsh_state *state, char **environ);


void mrsh_source_profile(struct mrsh_state *state);


void mrsh_source_env(struct mrsh_state *state);


bool mrsh_run_exit_trap(struct mrsh_state *state);

#endif
