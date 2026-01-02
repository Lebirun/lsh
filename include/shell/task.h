#ifndef SHELL_TASK_H
#define SHELL_TASK_H

#include "shell/shell.h"
#include "shell/word.h"


#define TASK_STATUS_WAIT -1

#define TASK_STATUS_ERROR -2

#define TASK_STATUS_STOPPED -3

#define TASK_STATUS_INTERRUPTED -4

struct mrsh_context;


int run_word(struct mrsh_context *ctx, struct mrsh_word **word_ptr);

int expand_word(struct mrsh_context *ctx, const struct mrsh_word *word,
	struct mrsh_array *fields);
int run_simple_command(struct mrsh_context *ctx, struct mrsh_simple_command *sc);
int run_command(struct mrsh_context *ctx, struct mrsh_command *cmd);
int run_and_or_list(struct mrsh_context *ctx, struct mrsh_and_or_list *and_or_list);
int run_pipeline(struct mrsh_context *ctx, struct mrsh_pipeline *pipeline);
int run_command_list_array(struct mrsh_context *ctx, struct mrsh_array *array);

#endif
