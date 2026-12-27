#ifndef SHELL_TASK_H
#define SHELL_TASK_H

#include "shell/shell.h"
#include "shell/word.h"


#define TASK_STATUS_WAIT -1

#define TASK_STATUS_ERROR -2

#define TASK_STATUS_STOPPED -3

#define TASK_STATUS_INTERRUPTED -4

struct lsh_context;


int run_word(struct lsh_context *ctx, struct lsh_word **word_ptr);

int expand_word(struct lsh_context *ctx, const struct lsh_word *word,
	struct lsh_array *fields);
int run_simple_command(struct lsh_context *ctx, struct lsh_simple_command *sc);
int run_command(struct lsh_context *ctx, struct lsh_command *cmd);
int run_and_or_list(struct lsh_context *ctx, struct lsh_and_or_list *and_or_list);
int run_pipeline(struct lsh_context *ctx, struct lsh_pipeline *pipeline);
int run_command_list_array(struct lsh_context *ctx, struct lsh_array *array);

#endif
