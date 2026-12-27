#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <lsh/buffer.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "ast.h"

bool lsh_position_valid(const struct lsh_position *pos) {
	return pos->line > 0;
}

bool lsh_range_valid(const struct lsh_range *range) {
	return lsh_position_valid(&range->begin) &&
		lsh_position_valid(&range->end);
}

void lsh_node_destroy(struct lsh_node *node) {
	switch (node->type) {
	case LSH_NODE_PROGRAM:;
		struct lsh_program *prog = lsh_node_get_program(node);
		lsh_program_destroy(prog);
		return;
	case LSH_NODE_COMMAND_LIST:;
		struct lsh_command_list *cl = lsh_node_get_command_list(node);
		lsh_command_list_destroy(cl);
		return;
	case LSH_NODE_AND_OR_LIST:;
		struct lsh_and_or_list *aol = lsh_node_get_and_or_list(node);
		lsh_and_or_list_destroy(aol);
		return;
	case LSH_NODE_COMMAND:;
		struct lsh_command *cmd = lsh_node_get_command(node);
		lsh_command_destroy(cmd);
		return;
	case LSH_NODE_WORD:;
		struct lsh_word *word = lsh_node_get_word(node);
		lsh_word_destroy(word);
		return;
	}
	abort();
}

void lsh_word_destroy(struct lsh_word *word) {
	if (word == NULL) {
		return;
	}

	switch (word->type) {
	case LSH_WORD_STRING:;
		struct lsh_word_string *ws = lsh_word_get_string(word);
		free(ws->str);
		free(ws);
		return;
	case LSH_WORD_PARAMETER:;
		struct lsh_word_parameter *wp = lsh_word_get_parameter(word);
		free(wp->name);
		lsh_word_destroy(wp->arg);
		free(wp);
		return;
	case LSH_WORD_COMMAND:;
		struct lsh_word_command *wc = lsh_word_get_command(word);
		lsh_program_destroy(wc->program);
		free(wc);
		return;
	case LSH_WORD_ARITHMETIC:;
		struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(word);
		lsh_word_destroy(wa->body);
		free(wa);
		return;
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);
		for (size_t i = 0; i < wl->children.len; ++i) {
			struct lsh_word *child = wl->children.data[i];
			lsh_word_destroy(child);
		}
		lsh_array_finish(&wl->children);
		free(wl);
		return;
	}
	abort();
}

void lsh_io_redirect_destroy(struct lsh_io_redirect *redir) {
	if (redir == NULL) {
		return;
	}
	lsh_word_destroy(redir->name);
	for (size_t i = 0; i < redir->here_document.len; ++i) {
		struct lsh_word *line = redir->here_document.data[i];
		lsh_word_destroy(line);
	}
	lsh_array_finish(&redir->here_document);
	free(redir);
}

void lsh_assignment_destroy(struct lsh_assignment *assign) {
	if (assign == NULL) {
		return;
	}
	free(assign->name);
	lsh_word_destroy(assign->value);
	free(assign);
}

void command_list_array_finish(struct lsh_array *cmds) {
	for (size_t i = 0; i < cmds->len; ++i) {
		struct lsh_command_list *l = cmds->data[i];
		lsh_command_list_destroy(l);
	}
	lsh_array_finish(cmds);
}

void case_item_destroy(struct lsh_case_item *item) {
	for (size_t j = 0; j < item->patterns.len; ++j) {
		struct lsh_word *pattern = item->patterns.data[j];
		lsh_word_destroy(pattern);
	}
	lsh_array_finish(&item->patterns);
	command_list_array_finish(&item->body);
	free(item);
}

void lsh_command_destroy(struct lsh_command *cmd) {
	if (cmd == NULL) {
		return;
	}

	switch (cmd->type) {
	case LSH_SIMPLE_COMMAND:;
		struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);
		lsh_word_destroy(sc->name);
		for (size_t i = 0; i < sc->arguments.len; ++i) {
			struct lsh_word *arg = sc->arguments.data[i];
			lsh_word_destroy(arg);
		}
		lsh_array_finish(&sc->arguments);
		for (size_t i = 0; i < sc->io_redirects.len; ++i) {
			struct lsh_io_redirect *redir = sc->io_redirects.data[i];
			lsh_io_redirect_destroy(redir);
		}
		lsh_array_finish(&sc->io_redirects);
		for (size_t i = 0; i < sc->assignments.len; ++i) {
			struct lsh_assignment *assign = sc->assignments.data[i];
			lsh_assignment_destroy(assign);
		}
		lsh_array_finish(&sc->assignments);
		free(sc);
		return;
	case LSH_BRACE_GROUP:;
		struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
		command_list_array_finish(&bg->body);
		free(bg);
		return;
	case LSH_SUBSHELL:;
		struct lsh_subshell *s = lsh_command_get_subshell(cmd);
		command_list_array_finish(&s->body);
		free(s);
		return;
	case LSH_IF_CLAUSE:;
		struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
		command_list_array_finish(&ic->condition);
		command_list_array_finish(&ic->body);
		lsh_command_destroy(ic->else_part);
		free(ic);
		return;
	case LSH_FOR_CLAUSE:;
		struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);
		free(fc->name);
		for (size_t i = 0; i < fc->word_list.len; ++i) {
			struct lsh_word *word = fc->word_list.data[i];
			lsh_word_destroy(word);
		}
		lsh_array_finish(&fc->word_list);
		command_list_array_finish(&fc->body);
		free(fc);
		return;
	case LSH_LOOP_CLAUSE:;
		struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
		command_list_array_finish(&lc->condition);
		command_list_array_finish(&lc->body);
		free(lc);
		return;
	case LSH_CASE_CLAUSE:;
		struct lsh_case_clause *cc = lsh_command_get_case_clause(cmd);
		lsh_word_destroy(cc->word);
		for (size_t i = 0; i < cc->items.len; ++i) {
			struct lsh_case_item *item = cc->items.data[i];
			case_item_destroy(item);
		}
		lsh_array_finish(&cc->items);
		free(cc);
		return;
	case LSH_FUNCTION_DEFINITION:;
		struct lsh_function_definition *fd =
			lsh_command_get_function_definition(cmd);
		free(fd->name);
		lsh_command_destroy(fd->body);
		for (size_t i = 0; i < fd->io_redirects.len; ++i) {
			struct lsh_io_redirect *redir = fd->io_redirects.data[i];
			lsh_io_redirect_destroy(redir);
		}
		lsh_array_finish(&fd->io_redirects);
		free(fd);
		return;
	}
	abort();
}

void lsh_and_or_list_destroy(struct lsh_and_or_list *and_or_list) {
	if (and_or_list == NULL) {
		return;
	}

	switch (and_or_list->type) {
	case LSH_AND_OR_LIST_PIPELINE:;
		struct lsh_pipeline *p = lsh_and_or_list_get_pipeline(and_or_list);
		for (size_t i = 0; i < p->commands.len; ++i) {
			struct lsh_command *cmd = p->commands.data[i];
			lsh_command_destroy(cmd);
		}
		lsh_array_finish(&p->commands);
		free(p);
		return;
	case LSH_AND_OR_LIST_BINOP:;
		struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
		lsh_and_or_list_destroy(binop->left);
		lsh_and_or_list_destroy(binop->right);
		free(binop);
		return;
	}
	abort();
}

struct lsh_command_list *lsh_command_list_create(void) {
	struct lsh_command_list *list = calloc(1, sizeof(struct lsh_command_list));
	list->node.type = LSH_NODE_COMMAND_LIST;
	return list;
}

void lsh_command_list_destroy(struct lsh_command_list *l) {
	if (l == NULL) {
		return;
	}

	lsh_and_or_list_destroy(l->and_or_list);
	free(l);
}

struct lsh_program *lsh_program_create(void) {
	struct lsh_program *prog = calloc(1, sizeof(struct lsh_program));
	prog->node.type = LSH_NODE_PROGRAM;
	return prog;
}

void lsh_program_destroy(struct lsh_program *prog) {
	if (prog == NULL) {
		return;
	}

	command_list_array_finish(&prog->body);
	free(prog);
}

struct lsh_word *lsh_node_get_word(const struct lsh_node *node) {
	assert(node->type == LSH_NODE_WORD);
	return (struct lsh_word *)node;
}

struct lsh_command *lsh_node_get_command(const struct lsh_node *node) {
	assert(node->type == LSH_NODE_COMMAND);
	return (struct lsh_command *)node;
}

struct lsh_and_or_list *lsh_node_get_and_or_list(
		const struct lsh_node *node) {
	assert(node->type == LSH_NODE_AND_OR_LIST);
	return (struct lsh_and_or_list *)node;
}

struct lsh_command_list *lsh_node_get_command_list(
		const struct lsh_node *node) {
	assert(node->type == LSH_NODE_COMMAND_LIST);
	return (struct lsh_command_list *)node;
}

struct lsh_program *lsh_node_get_program(const struct lsh_node *node) {
	assert(node->type == LSH_NODE_PROGRAM);
	return (struct lsh_program *)node;
}

struct lsh_word_string *lsh_word_string_create(char *str,
		bool single_quoted) {
	struct lsh_word_string *ws = calloc(1, sizeof(struct lsh_word_string));
	ws->word.node.type = LSH_NODE_WORD;
	ws->word.type = LSH_WORD_STRING;
	ws->str = str;
	ws->single_quoted = single_quoted;
	return ws;
}

struct lsh_word_parameter *lsh_word_parameter_create(char *name,
		enum lsh_word_parameter_op op, bool colon, struct lsh_word *arg) {
	struct lsh_word_parameter *wp =
		calloc(1, sizeof(struct lsh_word_parameter));
	wp->word.node.type = LSH_NODE_WORD;
	wp->word.type = LSH_WORD_PARAMETER;
	wp->name = name;
	wp->op = op;
	wp->colon = colon;
	wp->arg = arg;
	return wp;
}

struct lsh_word_command *lsh_word_command_create(struct lsh_program *prog,
		bool back_quoted) {
	struct lsh_word_command *wc =
		calloc(1, sizeof(struct lsh_word_command));
	wc->word.node.type = LSH_NODE_WORD;
	wc->word.type = LSH_WORD_COMMAND;
	wc->program = prog;
	wc->back_quoted = back_quoted;
	return wc;
}

struct lsh_word_arithmetic *lsh_word_arithmetic_create(
		struct lsh_word *body) {
	struct lsh_word_arithmetic *wa =
		calloc(1, sizeof(struct lsh_word_arithmetic));
	wa->word.node.type = LSH_NODE_WORD;
	wa->word.type = LSH_WORD_ARITHMETIC;
	wa->body = body;
	return wa;
}

struct lsh_word_list *lsh_word_list_create(struct lsh_array *children,
		bool double_quoted) {
	struct lsh_word_list *wl = calloc(1, sizeof(struct lsh_word_list));
	wl->word.node.type = LSH_NODE_WORD;
	wl->word.type = LSH_WORD_LIST;
	if (children != NULL) {
		wl->children = *children;
	}
	wl->double_quoted = double_quoted;
	return wl;
}

struct lsh_word_string *lsh_word_get_string(const struct lsh_word *word) {
	assert(word->type == LSH_WORD_STRING);
	return (struct lsh_word_string *)word;
}

struct lsh_word_parameter *lsh_word_get_parameter(
		const struct lsh_word *word) {
	assert(word->type == LSH_WORD_PARAMETER);
	return (struct lsh_word_parameter *)word;
}

struct lsh_word_command *lsh_word_get_command(const struct lsh_word *word) {
	assert(word->type == LSH_WORD_COMMAND);
	return (struct lsh_word_command *)word;
}

struct lsh_word_arithmetic *lsh_word_get_arithmetic(
		const struct lsh_word *word) {
	assert(word->type == LSH_WORD_ARITHMETIC);
	return (struct lsh_word_arithmetic *)word;
}

struct lsh_word_list *lsh_word_get_list(const struct lsh_word *word) {
	assert(word->type == LSH_WORD_LIST);
	return (struct lsh_word_list *)word;
}

struct lsh_simple_command *lsh_simple_command_create(struct lsh_word *name,
		struct lsh_array *arguments, struct lsh_array *io_redirects,
		struct lsh_array *assignments) {
	struct lsh_simple_command *cmd =
		calloc(1, sizeof(struct lsh_simple_command));
	cmd->command.node.type = LSH_NODE_COMMAND;
	cmd->command.type = LSH_SIMPLE_COMMAND;
	cmd->name = name;
	cmd->arguments = *arguments;
	cmd->io_redirects = *io_redirects;
	cmd->assignments = *assignments;
	return cmd;
}

struct lsh_brace_group *lsh_brace_group_create(struct lsh_array *body) {
	struct lsh_brace_group *bg = calloc(1, sizeof(struct lsh_brace_group));
	bg->command.node.type = LSH_NODE_COMMAND;
	bg->command.type = LSH_BRACE_GROUP;
	bg->body = *body;
	return bg;
}

struct lsh_subshell *lsh_subshell_create(struct lsh_array *body) {
	struct lsh_subshell *s = calloc(1, sizeof(struct lsh_subshell));
	s->command.node.type = LSH_NODE_COMMAND;
	s->command.type = LSH_SUBSHELL;
	s->body = *body;
	return s;
}

struct lsh_if_clause *lsh_if_clause_create(struct lsh_array *condition,
		struct lsh_array *body, struct lsh_command *else_part) {
	struct lsh_if_clause *ic = calloc(1, sizeof(struct lsh_if_clause));
	ic->command.node.type = LSH_NODE_COMMAND;
	ic->command.type = LSH_IF_CLAUSE;
	ic->condition = *condition;
	ic->body = *body;
	ic->else_part = else_part;
	return ic;
}

struct lsh_for_clause *lsh_for_clause_create(char *name, bool in,
		struct lsh_array *word_list, struct lsh_array *body) {
	struct lsh_for_clause *fc = calloc(1, sizeof(struct lsh_for_clause));
	fc->command.node.type = LSH_NODE_COMMAND;
	fc->command.type = LSH_FOR_CLAUSE;
	fc->name = name;
	fc->in = in;
	fc->word_list = *word_list;
	fc->body = *body;
	return fc;
}

struct lsh_loop_clause *lsh_loop_clause_create(enum lsh_loop_type type,
		struct lsh_array *condition, struct lsh_array *body) {
	struct lsh_loop_clause *lc = calloc(1, sizeof(struct lsh_loop_clause));
	lc->command.node.type = LSH_NODE_COMMAND;
	lc->command.type = LSH_LOOP_CLAUSE;
	lc->type = type;
	lc->condition = *condition;
	lc->body = *body;
	return lc;
}

struct lsh_case_clause *lsh_case_clause_create(struct lsh_word *word,
		struct lsh_array *items) {
	struct lsh_case_clause *cc = calloc(1, sizeof(struct lsh_case_clause));
	cc->command.node.type = LSH_NODE_COMMAND;
	cc->command.type = LSH_CASE_CLAUSE;
	cc->word = word;
	cc->items = *items;
	return cc;
}

struct lsh_function_definition *lsh_function_definition_create(char *name,
		struct lsh_command *body, struct lsh_array *io_redirects) {
	struct lsh_function_definition *fd =
		calloc(1, sizeof(struct lsh_function_definition));
	fd->command.node.type = LSH_NODE_COMMAND;
	fd->command.type = LSH_FUNCTION_DEFINITION;
	fd->name = name;
	fd->body = body;
	fd->io_redirects = *io_redirects;
	return fd;
}

struct lsh_simple_command *lsh_command_get_simple_command(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_SIMPLE_COMMAND);
	return (struct lsh_simple_command *)cmd;
}

struct lsh_brace_group *lsh_command_get_brace_group(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_BRACE_GROUP);
	return (struct lsh_brace_group *)cmd;
}

struct lsh_subshell *lsh_command_get_subshell(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_SUBSHELL);
	return (struct lsh_subshell *)cmd;
}

struct lsh_if_clause *lsh_command_get_if_clause(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_IF_CLAUSE);
	return (struct lsh_if_clause *)cmd;
}

struct lsh_for_clause *lsh_command_get_for_clause(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_FOR_CLAUSE);
	return (struct lsh_for_clause *)cmd;
}

struct lsh_loop_clause *lsh_command_get_loop_clause(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_LOOP_CLAUSE);
	return (struct lsh_loop_clause *)cmd;
}

struct lsh_case_clause *lsh_command_get_case_clause(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_CASE_CLAUSE);
	return (struct lsh_case_clause *)cmd;
}

struct lsh_function_definition *lsh_command_get_function_definition(
		const struct lsh_command *cmd) {
	assert(cmd->type == LSH_FUNCTION_DEFINITION);
	return (struct lsh_function_definition *)cmd;
}

struct lsh_pipeline *lsh_pipeline_create(struct lsh_array *commands,
		bool bang) {
	struct lsh_pipeline *pl = calloc(1, sizeof(struct lsh_pipeline));
	pl->and_or_list.node.type = LSH_NODE_AND_OR_LIST;
	pl->and_or_list.type = LSH_AND_OR_LIST_PIPELINE;
	pl->commands = *commands;
	pl->bang = bang;
	return pl;
}

struct lsh_binop *lsh_binop_create(enum lsh_binop_type type,
		struct lsh_and_or_list *left, struct lsh_and_or_list *right) {
	struct lsh_binop *binop = calloc(1, sizeof(struct lsh_binop));
	binop->and_or_list.node.type = LSH_NODE_AND_OR_LIST;
	binop->and_or_list.type = LSH_AND_OR_LIST_BINOP;
	binop->type = type;
	binop->left = left;
	binop->right = right;
	return binop;
}

struct lsh_pipeline *lsh_and_or_list_get_pipeline(
		const struct lsh_and_or_list *and_or_list) {
	assert(and_or_list->type == LSH_AND_OR_LIST_PIPELINE);
	return (struct lsh_pipeline *)and_or_list;
}

struct lsh_binop *lsh_and_or_list_get_binop(
		const struct lsh_and_or_list *and_or_list) {
	assert(and_or_list->type == LSH_AND_OR_LIST_BINOP);
	return (struct lsh_binop *)and_or_list;
}

static void node_array_for_each(struct lsh_array *nodes,
		lsh_node_iterator_func iterator, void *user_data) {
	for (size_t i = 0; i < nodes->len; ++i) {
		struct lsh_node *node = nodes->data[i];
		lsh_node_for_each(node, iterator, user_data);
	}
}

void lsh_node_for_each(struct lsh_node *node,
		lsh_node_iterator_func iterator, void *user_data) {
	iterator(node, user_data);

	switch (node->type) {
	case LSH_NODE_PROGRAM:;
		struct lsh_program *program = lsh_node_get_program(node);
		node_array_for_each(&program->body, iterator, user_data);
		return;
	case LSH_NODE_COMMAND_LIST:;
		struct lsh_command_list *list = lsh_node_get_command_list(node);
		lsh_node_for_each(&list->and_or_list->node, iterator, user_data);
		return;
	case LSH_NODE_AND_OR_LIST:;
		struct lsh_and_or_list *and_or_list = lsh_node_get_and_or_list(node);
		switch (and_or_list->type) {
		case LSH_AND_OR_LIST_BINOP:;
			struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
			lsh_node_for_each(&binop->left->node, iterator, user_data);
			lsh_node_for_each(&binop->right->node, iterator, user_data);
			return;
		case LSH_AND_OR_LIST_PIPELINE:;
			struct lsh_pipeline *pipeline =
				lsh_and_or_list_get_pipeline(and_or_list);
			node_array_for_each(&pipeline->commands, iterator, user_data);
			return;
		}
		abort();
	case LSH_NODE_COMMAND:;
		struct lsh_command *cmd = lsh_node_get_command(node);
		switch (cmd->type) {
		case LSH_SIMPLE_COMMAND:;
			struct lsh_simple_command *sc =
				lsh_command_get_simple_command(cmd);
			if (sc->name != NULL) {
				lsh_node_for_each(&sc->name->node, iterator, user_data);
			}
			node_array_for_each(&sc->arguments, iterator, user_data);
			
			return;
		case LSH_BRACE_GROUP:;
			struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
			node_array_for_each(&bg->body, iterator, user_data);
			return;
		case LSH_SUBSHELL:;
			struct lsh_subshell *ss = lsh_command_get_subshell(cmd);
			node_array_for_each(&ss->body, iterator, user_data);
			return;
		case LSH_IF_CLAUSE:;
			struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
			node_array_for_each(&ic->condition, iterator, user_data);
			node_array_for_each(&ic->body, iterator, user_data);
			if (ic->else_part != NULL) {
				lsh_node_for_each(&ic->else_part->node, iterator, user_data);
			}
			return;
		case LSH_FOR_CLAUSE:;
			struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);
			node_array_for_each(&fc->word_list, iterator, user_data);
			node_array_for_each(&fc->body, iterator, user_data);
			return;
		case LSH_LOOP_CLAUSE:;
			struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
			node_array_for_each(&lc->condition, iterator, user_data);
			node_array_for_each(&lc->body, iterator, user_data);
			return;
		case LSH_CASE_CLAUSE:;
			struct lsh_case_clause *cc = lsh_command_get_case_clause(cmd);
			lsh_node_for_each(&cc->word->node, iterator, user_data);
			
			return;
		case LSH_FUNCTION_DEFINITION:;
			struct lsh_function_definition *fn =
				lsh_command_get_function_definition(cmd);
			lsh_node_for_each(&fn->body->node, iterator, user_data);
			return;
		}
		abort();
	case LSH_NODE_WORD:;
		struct lsh_word *word = lsh_node_get_word(node);
		switch (word->type) {
		case LSH_WORD_STRING:
			return;
		case LSH_WORD_PARAMETER:;
			struct lsh_word_parameter *wp = lsh_word_get_parameter(word);
			if (wp->arg != NULL) {
				lsh_node_for_each(&wp->arg->node, iterator, user_data);
			}
			return;
		case LSH_WORD_COMMAND:;
			struct lsh_word_command *wc =	lsh_word_get_command(word);
			if (wc->program != NULL) {
				lsh_node_for_each(&wc->program->node, iterator, user_data);
			}
			return;
		case LSH_WORD_ARITHMETIC:;
			struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(word);
			lsh_node_for_each(&wa->body->node, iterator, user_data);
			return;
		case LSH_WORD_LIST:;
			struct lsh_word_list *wl = lsh_word_get_list(word);
			node_array_for_each(&wl->children, iterator, user_data);
			return;
		}
		abort();
	}
	abort();
}

static void position_next(struct lsh_position *dst,
		const struct lsh_position *src) {
	*dst = *src;
	++dst->offset;
	++dst->column;
}

void lsh_word_range(struct lsh_word *word, struct lsh_position *begin,
		struct lsh_position *end) {
	if (begin == NULL && end == NULL) {
		return;
	}

	struct lsh_position _begin, _end;
	if (begin == NULL) {
		begin = &_begin;
	}
	if (end == NULL) {
		end = &_end;
	}

	switch (word->type) {
	case LSH_WORD_STRING:;
		struct lsh_word_string *ws = lsh_word_get_string(word);
		*begin = ws->range.begin;
		*end = ws->range.end;
		return;
	case LSH_WORD_PARAMETER:;
		struct lsh_word_parameter *wp = lsh_word_get_parameter(word);
		*begin = wp->dollar_pos;
		if (lsh_position_valid(&wp->rbrace_pos)) {
			position_next(end, &wp->rbrace_pos);
		} else {
			*end = wp->name_range.end;
		}
		return;
	case LSH_WORD_COMMAND:;
		struct lsh_word_command *wc = lsh_word_get_command(word);
		*begin = wc->range.begin;
		*end = wc->range.end;
		return;
	case LSH_WORD_ARITHMETIC:
		abort(); 
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);
		if (wl->children.len == 0) {
			*begin = *end = (struct lsh_position){0};
		} else {
			struct lsh_word *first = wl->children.data[0];
			struct lsh_word *last = wl->children.data[wl->children.len - 1];
			lsh_word_range(first, begin, NULL);
			lsh_word_range(last, NULL, end);
		}
		return;
	}
	abort();
}

void lsh_command_range(struct lsh_command *cmd, struct lsh_position *begin,
		struct lsh_position *end) {
	if (begin == NULL && end == NULL) {
		return;
	}

	struct lsh_position _begin, _end;
	if (begin == NULL) {
		begin = &_begin;
	}
	if (end == NULL) {
		end = &_end;
	}

	switch (cmd->type) {
	case LSH_SIMPLE_COMMAND:;
		struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);

		if (sc->name != NULL) {
			lsh_word_range(sc->name, begin, end);
		} else {
			assert(sc->assignments.len > 0);
			struct lsh_assignment *first = sc->assignments.data[0];
			*begin = first->name_range.begin;
			*end = *begin; 
		}

		struct lsh_position maybe_end;
		for (size_t i = 0; i < sc->arguments.len; ++i) {
			struct lsh_word *arg = sc->arguments.data[i];
			lsh_word_range(arg, NULL, &maybe_end);
			if (maybe_end.offset > end->offset) {
				*end = maybe_end;
			}
		}
		for (size_t i = 0; i < sc->io_redirects.len; ++i) {
			struct lsh_io_redirect *redir = sc->io_redirects.data[i];
			lsh_word_range(redir->name, NULL, &maybe_end);
			if (maybe_end.offset > end->offset) {
				*end = maybe_end;
			}
		}
		for (size_t i = 0; i < sc->assignments.len; ++i) {
			struct lsh_assignment *assign = sc->assignments.data[i];
			lsh_word_range(assign->value, NULL, &maybe_end);
			if (maybe_end.offset > end->offset) {
				*end = maybe_end;
			}
		}
		return;
	case LSH_BRACE_GROUP:;
		struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
		*begin = bg->lbrace_pos;
		position_next(end, &bg->rbrace_pos);
		return;
	case LSH_SUBSHELL:;
		struct lsh_subshell *s = lsh_command_get_subshell(cmd);
		*begin = s->lparen_pos;
		position_next(end, &s->rparen_pos);
		return;
	case LSH_IF_CLAUSE:;
		struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
		*begin = ic->if_range.begin;
		*end = ic->fi_range.end;
		return;
	case LSH_FOR_CLAUSE:;
		struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);
		*begin = fc->for_range.begin;
		*end = fc->done_range.end;
		return;
	case LSH_LOOP_CLAUSE:;
		struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
		*begin = lc->while_until_range.begin;
		*end = lc->done_range.end;
		return;
	case LSH_CASE_CLAUSE:;
		struct lsh_case_clause *cc = lsh_command_get_case_clause(cmd);
		*begin = cc->case_range.begin;
		*end = cc->esac_range.end;
		return;
	case LSH_FUNCTION_DEFINITION:;
		struct lsh_function_definition *fd =
			lsh_command_get_function_definition(cmd);
		*begin = fd->name_range.begin;
		lsh_command_range(fd->body, NULL, end);
	}
	abort();
}

static void buffer_append_str(struct lsh_buffer *buf, const char *str) {
	lsh_buffer_append(buf, str, strlen(str));
}

static void word_str(const struct lsh_word *word, struct lsh_buffer *buf) {
	switch (word->type) {
	case LSH_WORD_STRING:;
		const struct lsh_word_string *ws = lsh_word_get_string(word);
		buffer_append_str(buf, ws->str);
		return;
	case LSH_WORD_PARAMETER:
	case LSH_WORD_COMMAND:
	case LSH_WORD_ARITHMETIC:
		abort();
	case LSH_WORD_LIST:;
		const struct lsh_word_list *wl = lsh_word_get_list(word);
		for (size_t i = 0; i < wl->children.len; ++i) {
			const struct lsh_word *child = wl->children.data[i];
			word_str(child, buf);
		}
		return;
	}
	abort();
}

char *lsh_word_str(const struct lsh_word *word) {
	struct lsh_buffer buf = {0};
	word_str(word, &buf);
	lsh_buffer_append_char(&buf, '\0');
	return lsh_buffer_steal(&buf);
}

static const char *binop_type_str(enum lsh_binop_type t) {
	switch (t) {
	case LSH_BINOP_AND:
		return "&&";
	case LSH_BINOP_OR:
		return "||";
	}
	abort();
}

static void node_format(struct lsh_node *node, struct lsh_buffer *buf);

static void node_array_format(struct lsh_array *array, const char *sep,
		struct lsh_buffer *buf) {
	for (size_t i = 0; i < array->len; i++) {
		struct lsh_node *node = array->data[i];
		if (i > 0) {
			buffer_append_str(buf, sep);
		}
		node_format(node, buf);
	}
}

static void node_format(struct lsh_node *node, struct lsh_buffer *buf) {
	switch (node->type) {
	case LSH_NODE_PROGRAM:;
		struct lsh_program *program = lsh_node_get_program(node);
		node_array_format(&program->body, " ", buf);
		return;
	case LSH_NODE_COMMAND_LIST:;
		struct lsh_command_list *list = lsh_node_get_command_list(node);
		node_format(&list->and_or_list->node, buf);
		buffer_append_str(buf, list->ampersand ? " &" : ";");
		return;
	case LSH_NODE_AND_OR_LIST:;
		struct lsh_and_or_list *and_or_list = lsh_node_get_and_or_list(node);
		switch (and_or_list->type) {
		case LSH_AND_OR_LIST_BINOP:;
			struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
			node_format(&binop->left->node, buf);
			lsh_buffer_append_char(buf, ' ');
			buffer_append_str(buf, binop_type_str(binop->type));
			lsh_buffer_append_char(buf, ' ');
			node_format(&binop->right->node, buf);
			return;
		case LSH_AND_OR_LIST_PIPELINE:;
			struct lsh_pipeline *pipeline =
				lsh_and_or_list_get_pipeline(and_or_list);
			if (pipeline->bang) {
				buffer_append_str(buf, "! ");
			}
			node_array_format(&pipeline->commands, " | ", buf);
			return;
		}
		abort();
	case LSH_NODE_COMMAND:;
		struct lsh_command *cmd = lsh_node_get_command(node);
		switch (cmd->type) {
		case LSH_SIMPLE_COMMAND:;
			struct lsh_simple_command *sc =
				lsh_command_get_simple_command(cmd);
			if (sc->name != NULL) {
				node_format(&sc->name->node, buf);
				lsh_buffer_append_char(buf, ' ');
			}
			node_array_format(&sc->arguments, " ", buf);
			
			return;
		case LSH_BRACE_GROUP:;
			struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
			buffer_append_str(buf, "{ ");
			node_array_format(&bg->body, " ", buf);
			buffer_append_str(buf, "; }");
			return;
		case LSH_SUBSHELL:;
			struct lsh_subshell *ss = lsh_command_get_subshell(cmd);
			lsh_buffer_append_char(buf, '(');
			node_array_format(&ss->body, " ", buf);
			lsh_buffer_append_char(buf, ')');
			return;
		case LSH_IF_CLAUSE:;
			struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
			buffer_append_str(buf, "if ");
			node_array_format(&ic->condition, " ", buf);
			buffer_append_str(buf, "then ");
			node_array_format(&ic->body, " ", buf);
			if (ic->else_part != NULL) {
				
				buffer_append_str(buf, "else ");
				node_format(&ic->else_part->node, buf);
			}
			buffer_append_str(buf, "fi");
			return;
		case LSH_FOR_CLAUSE:;
			
			
			return;
		case LSH_LOOP_CLAUSE:;
			struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
			buffer_append_str(buf,
				lc->type == LSH_LOOP_WHILE ? "while " : "until ");
			node_array_format(&lc->condition, " ", buf);
			buffer_append_str(buf, "do ");
			node_array_format(&lc->body, " ", buf);
			buffer_append_str(buf, "done");
			return;
		case LSH_CASE_CLAUSE:;
			
			
			return;
		case LSH_FUNCTION_DEFINITION:;
			struct lsh_function_definition *fn =
				lsh_command_get_function_definition(cmd);
			buffer_append_str(buf, fn->name);
			buffer_append_str(buf, "()");
			node_format(&fn->body->node, buf);
			
			return;
		}
		abort();
	case LSH_NODE_WORD:;
		
		struct lsh_word *word = lsh_node_get_word(node);
		switch (word->type) {
		case LSH_WORD_STRING:;
			struct lsh_word_string *ws = lsh_word_get_string(word);
			if (ws->single_quoted) {
				lsh_buffer_append_char(buf, '\'');
			}
			buffer_append_str(buf, ws->str);
			if (ws->single_quoted) {
				lsh_buffer_append_char(buf, '\'');
			}
			return;
		case LSH_WORD_PARAMETER:;
			struct lsh_word_parameter *wp = lsh_word_get_parameter(word);
			buffer_append_str(buf, "${");
			if (wp->arg != NULL) {
				node_format(&wp->arg->node, buf);
			}
			buffer_append_str(buf, "}");
			return;
		case LSH_WORD_COMMAND:;
			struct lsh_word_command *wc =	lsh_word_get_command(word);
			buffer_append_str(buf, wc->back_quoted ? "`" : "$(");
			if (wc->program != NULL) {
				node_format(&wc->program->node, buf);
			}
			buffer_append_str(buf, wc->back_quoted ? "`" : ")");
			return;
		case LSH_WORD_ARITHMETIC:;
			struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(word);
			node_format(&wa->body->node, buf);
			return;
		case LSH_WORD_LIST:;
			struct lsh_word_list *wl = lsh_word_get_list(word);
			if (wl->double_quoted) {
				lsh_buffer_append_char(buf, '"');
			}
			node_array_format(&wl->children, "", buf);
			if (wl->double_quoted) {
				lsh_buffer_append_char(buf, '"');
			}
			return;
		}
		abort();
	}
	abort();
}

char *lsh_node_format(struct lsh_node *node) {
	struct lsh_buffer buf = {0};
	node_format(node, &buf);
	lsh_buffer_append_char(&buf, '\0');
	return lsh_buffer_steal(&buf);
}

struct lsh_node *lsh_node_copy(const struct lsh_node *node) {
	switch (node->type) {
	case LSH_NODE_PROGRAM:;
		struct lsh_program *prog = lsh_node_get_program(node);
		struct lsh_program *prog_copy = lsh_program_copy(prog);
		return &prog_copy->node;
	case LSH_NODE_COMMAND_LIST:;
		struct lsh_command_list *cl = lsh_node_get_command_list(node);
		struct lsh_command_list *cl_copy = lsh_command_list_copy(cl);
		return &cl_copy->node;
	case LSH_NODE_AND_OR_LIST:;
		struct lsh_and_or_list *aol = lsh_node_get_and_or_list(node);
		struct lsh_and_or_list *aol_copy = lsh_and_or_list_copy(aol);
		return &aol_copy->node;
	case LSH_NODE_COMMAND:;
		struct lsh_command *cmd = lsh_node_get_command(node);
		struct lsh_command *cmd_copy = lsh_command_copy(cmd);
		return &cmd_copy->node;
	case LSH_NODE_WORD:;
		struct lsh_word *word = lsh_node_get_word(node);
		struct lsh_word *word_copy = lsh_word_copy(word);
		return &word_copy->node;
	}
	abort();
}

struct lsh_word *lsh_word_copy(const struct lsh_word *word) {
	switch (word->type) {
	case LSH_WORD_STRING:;
		struct lsh_word_string *ws = lsh_word_get_string(word);
		struct lsh_word_string *ws_copy =
			lsh_word_string_create(strdup(ws->str), ws->single_quoted);
		return &ws_copy->word;
	case LSH_WORD_PARAMETER:;
		struct lsh_word_parameter *wp = lsh_word_get_parameter(word);

		struct lsh_word *arg = NULL;
		if (wp->arg != NULL) {
			arg = lsh_word_copy(wp->arg);
		}

		struct lsh_word_parameter *wp_copy = lsh_word_parameter_create(
			strdup(wp->name), wp->op, wp->colon, arg);
		return &wp_copy->word;
	case LSH_WORD_COMMAND:;
		struct lsh_word_command *wc = lsh_word_get_command(word);
		struct lsh_word_command *wc_copy = lsh_word_command_create(
			lsh_program_copy(wc->program), wc->back_quoted);
		return &wc_copy->word;
	case LSH_WORD_ARITHMETIC:;
		struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(word);
		struct lsh_word_arithmetic *wa_copy = lsh_word_arithmetic_create(
			lsh_word_copy(wa->body));
		return &wa_copy->word;
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);
		struct lsh_array children = {0};
		lsh_array_reserve(&children, wl->children.len);
		for (size_t i = 0; i < wl->children.len; ++i) {
			struct lsh_word *child = wl->children.data[i];
			lsh_array_add(&children, lsh_word_copy(child));
		}
		struct lsh_word_list *wl_copy =
			lsh_word_list_create(&children, wl->double_quoted);
		return &wl_copy->word;
	}
	abort();
}

struct lsh_io_redirect *lsh_io_redirect_copy(
		const struct lsh_io_redirect *redir) {
	struct lsh_io_redirect *redir_copy =
		calloc(1, sizeof(struct lsh_io_redirect));
	redir_copy->io_number = redir->io_number;
	redir_copy->op = redir->op;
	redir_copy->name = lsh_word_copy(redir->name);

	lsh_array_reserve(&redir_copy->here_document, redir->here_document.len);
	for (size_t i = 0; i < redir->here_document.len; ++i) {
		struct lsh_word *line = redir->here_document.data[i];
		lsh_array_add(&redir_copy->here_document, lsh_word_copy(line));
	}

	return redir_copy;
}

struct lsh_assignment *lsh_assignment_copy(
		const struct lsh_assignment *assign) {
	struct lsh_assignment *assign_copy =
		calloc(1, sizeof(struct lsh_assignment));
	assign_copy->name = strdup(assign->name);
	assign_copy->value = lsh_word_copy(assign->value);
	return assign_copy;
}

static void command_list_array_copy(struct lsh_array *dst,
		const struct lsh_array *src) {
	lsh_array_reserve(dst, src->len);
	for (size_t i = 0; i < src->len; ++i) {
		struct lsh_command_list *l = src->data[i];
		lsh_array_add(dst, lsh_command_list_copy(l));
	}
}

static struct lsh_case_item *case_item_copy(const struct lsh_case_item *ci) {
	struct lsh_case_item *ci_copy = calloc(1, sizeof(struct lsh_case_item));

	lsh_array_reserve(&ci_copy->patterns, ci->patterns.len);
	for (size_t i = 0; i < ci->patterns.len; ++i) {
		struct lsh_word *pattern = ci->patterns.data[i];
		lsh_array_add(&ci_copy->patterns, lsh_word_copy(pattern));
	}

	command_list_array_copy(&ci_copy->body, &ci->body);

	return ci_copy;
}

struct lsh_command *lsh_command_copy(const struct lsh_command *cmd) {
	struct lsh_array io_redirects = {0};
	switch (cmd->type) {
	case LSH_SIMPLE_COMMAND:;
		struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);

		struct lsh_word *name = NULL;
		if (sc->name != NULL) {
			name = lsh_word_copy(sc->name);
		}

		struct lsh_array arguments = {0};
		lsh_array_reserve(&arguments, sc->arguments.len);
		for (size_t i = 0; i < sc->arguments.len; ++i) {
			struct lsh_word *arg = sc->arguments.data[i];
			lsh_array_add(&arguments, lsh_word_copy(arg));
		}

		lsh_array_reserve(&io_redirects, sc->io_redirects.len);
		for (size_t i = 0; i < sc->io_redirects.len; ++i) {
			struct lsh_io_redirect *redir = sc->io_redirects.data[i];
			lsh_array_add(&io_redirects, lsh_io_redirect_copy(redir));
		}

		struct lsh_array assignments = {0};
		lsh_array_reserve(&assignments, sc->assignments.len);
		for (size_t i = 0; i < sc->assignments.len; ++i) {
			struct lsh_assignment *assign = sc->assignments.data[i];
			lsh_array_add(&assignments, lsh_assignment_copy(assign));
		}

		struct lsh_simple_command *sc_copy = lsh_simple_command_create(
			name, &arguments, &io_redirects, &assignments);
		return &sc_copy->command;
	case LSH_BRACE_GROUP:;
		struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
		struct lsh_array bg_body = {0};
		command_list_array_copy(&bg_body, &bg->body);
		struct lsh_brace_group *bg_copy = lsh_brace_group_create(&bg_body);
		return &bg_copy->command;
	case LSH_SUBSHELL:;
		struct lsh_subshell *ss = lsh_command_get_subshell(cmd);
		struct lsh_array ss_body = {0};
		command_list_array_copy(&ss_body, &ss->body);
		struct lsh_subshell *ss_copy = lsh_subshell_create(&ss_body);
		return &ss_copy->command;
	case LSH_IF_CLAUSE:;
		struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);

		struct lsh_array ic_condition = {0};
		command_list_array_copy(&ic_condition, &ic->condition);

		struct lsh_array ic_body = {0};
		command_list_array_copy(&ic_body, &ic->body);

		struct lsh_command *else_part = NULL;
		if (ic->else_part != NULL) {
			else_part = lsh_command_copy(ic->else_part);
		}

		struct lsh_if_clause *ic_copy =
			lsh_if_clause_create(&ic_condition, &ic_body, else_part);
		return &ic_copy->command;
	case LSH_FOR_CLAUSE:;
		struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);

		struct lsh_array word_list = {0};
		lsh_array_reserve(&word_list, fc->word_list.len);
		for (size_t i = 0; i < fc->word_list.len; ++i) {
			struct lsh_word *word = fc->word_list.data[i];
			lsh_array_add(&word_list, lsh_word_copy(word));
		}

		struct lsh_array fc_body = {0};
		command_list_array_copy(&fc_body, &fc->body);

		struct lsh_for_clause *fc_copy = lsh_for_clause_create(
			strdup(fc->name), fc->in, &word_list, &fc_body);
		return &fc_copy->command;
	case LSH_LOOP_CLAUSE:;
		struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);

		struct lsh_array lc_condition = {0};
		command_list_array_copy(&lc_condition, &lc->condition);

		struct lsh_array lc_body = {0};
		command_list_array_copy(&lc_body, &lc->body);

		struct lsh_loop_clause *lc_copy =
			lsh_loop_clause_create(lc->type, &lc_condition, &lc_body);
		return &lc_copy->command;
	case LSH_CASE_CLAUSE:;
		struct lsh_case_clause *cc = lsh_command_get_case_clause(cmd);

		struct lsh_array items = {0};
		lsh_array_reserve(&items, cc->items.len);
		for (size_t i = 0; i < cc->items.len; ++i) {
			struct lsh_case_item *ci = cc->items.data[i];
			lsh_array_add(&items, case_item_copy(ci));
		}

		struct lsh_case_clause *cc_copy =
			lsh_case_clause_create(lsh_word_copy(cc->word), &items);
		return &cc_copy->command;
	case LSH_FUNCTION_DEFINITION:;
		struct lsh_function_definition *fd =
			lsh_command_get_function_definition(cmd);

		lsh_array_reserve(&io_redirects, fd->io_redirects.len);
		for (size_t i = 0; i < fd->io_redirects.len; ++i) {
			struct lsh_io_redirect *redir = fd->io_redirects.data[i];
			lsh_array_add(&io_redirects, lsh_io_redirect_copy(redir));
		}

		struct lsh_function_definition *fd_copy =
			lsh_function_definition_create(strdup(fd->name),
				lsh_command_copy(fd->body), &io_redirects);
		return &fd_copy->command;
	}
	abort();
}

struct lsh_and_or_list *lsh_and_or_list_copy(
		const struct lsh_and_or_list *and_or_list) {
	switch (and_or_list->type) {
	case LSH_AND_OR_LIST_PIPELINE:;
		struct lsh_pipeline *pl = lsh_and_or_list_get_pipeline(and_or_list);
		struct lsh_array commands = {0};
		lsh_array_reserve(&commands, pl->commands.len);
		for (size_t i = 0; i < pl->commands.len; ++i) {
			struct lsh_command *cmd = pl->commands.data[i];
			lsh_array_add(&commands, lsh_command_copy(cmd));
		}
		struct lsh_pipeline *p_copy =
			lsh_pipeline_create(&commands, pl->bang);
		return &p_copy->and_or_list;
	case LSH_AND_OR_LIST_BINOP:;
		struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
		struct lsh_binop *binop_copy = lsh_binop_create(binop->type,
			lsh_and_or_list_copy(binop->left),
			lsh_and_or_list_copy(binop->right));
		return &binop_copy->and_or_list;
	}
	abort();
}

struct lsh_command_list *lsh_command_list_copy(
		const struct lsh_command_list *l) {
	struct lsh_command_list *l_copy = lsh_command_list_create();
	l_copy->and_or_list = lsh_and_or_list_copy(l->and_or_list);
	l_copy->ampersand = l->ampersand;
	return l_copy;
}

struct lsh_program *lsh_program_copy(const struct lsh_program *prog) {
	struct lsh_program *prog_copy = lsh_program_create();
	command_list_array_copy(&prog_copy->body, &prog->body);
	return prog_copy;
}
