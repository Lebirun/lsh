#include <assert.h>
#include <lsh/ast.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define L_LINE "│ "
#define L_VAL  "├─"
#define L_LAST "└─"
#define L_GAP  "  "

static size_t make_sub_prefix(const char *prefix, bool last, char *buf) {
	if (buf != NULL) {
		memcpy(buf, prefix, strlen(prefix) + 1);
		strcat(buf, last ? L_GAP : L_LINE);
	}
	return strlen(prefix) + strlen(L_LINE) + 1;
}

static void print_prefix(const char *prefix, bool last) {
	printf("%s%s", prefix, last ? L_LAST : L_VAL);
}

static void print_range(const struct lsh_range *range) {
	printf("[%d:%d → %d:%d]", range->begin.line, range->begin.column,
		range->end.line, range->end.column);
}

static const char *word_parameter_op_str(enum lsh_word_parameter_op op) {
	switch (op) {
	case LSH_PARAM_NONE:
		return NULL;
	case LSH_PARAM_MINUS:
		return "-";
	case LSH_PARAM_EQUAL:
		return "=";
	case LSH_PARAM_QMARK:
		return "?";
	case LSH_PARAM_PLUS:
		return "+";
	case LSH_PARAM_LEADING_HASH:
		return "# (leading)";
	case LSH_PARAM_PERCENT:
		return "%";
	case LSH_PARAM_DPERCENT:
		return "%%";
	case LSH_PARAM_HASH:
		return "#";
	case LSH_PARAM_DHASH:
		return "##";
	}
	abort();
}

static void print_program(struct lsh_program *prog, const char *prefix);

static void print_word(struct lsh_word *word, const char *prefix) {
	char sub_prefix[make_sub_prefix(prefix, true, NULL)];

	switch (word->type) {
	case LSH_WORD_STRING:;
		struct lsh_word_string *ws = lsh_word_get_string(word);
		printf("word_string%s ", ws->single_quoted ? " (quoted)" : "");
		print_range(&ws->range);
		printf(" %s\n", ws->str);
		break;
	case LSH_WORD_PARAMETER:;
		struct lsh_word_parameter *wp = lsh_word_get_parameter(word);
		printf("word_parameter\n");

		print_prefix(prefix, wp->op == LSH_PARAM_NONE && wp->arg == NULL);
		printf("name %s\n", wp->name);

		if (wp->op != LSH_PARAM_NONE) {
			print_prefix(prefix, wp->arg == NULL);
			printf("op %s%s\n",
				wp->colon ? ":" : "", word_parameter_op_str(wp->op));
		}

		if (wp->arg != NULL) {
			make_sub_prefix(prefix, true, sub_prefix);

			print_prefix(prefix, true);
			printf("arg ─ ");
			print_word(wp->arg, sub_prefix);
		}
		break;
	case LSH_WORD_COMMAND:;
		struct lsh_word_command *wc = lsh_word_get_command(word);
		printf("word_command%s ─ ", wc->back_quoted ? " (quoted)" : "");
		print_program(wc->program, prefix);
		break;
	case LSH_WORD_ARITHMETIC:;
		struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(word);
		printf("word_arithmetic ─ ");
		print_word(wa->body, prefix);
		break;
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);
		printf("word_list%s\n", wl->double_quoted ? " (quoted)" : "");

		for (size_t i = 0; i < wl->children.len; ++i) {
			struct lsh_word *child = wl->children.data[i];
			bool last = i == wl->children.len - 1;

			make_sub_prefix(prefix, last, sub_prefix);

			print_prefix(prefix, last);
			print_word(child, sub_prefix);
		}
		break;
	}
}

static const char *io_redirect_op_str(enum lsh_io_redirect_op op) {
	switch (op) {
	case LSH_IO_LESS:
		return "<";
	case LSH_IO_GREAT:
		return ">";
	case LSH_IO_CLOBBER:
		return ">|";
	case LSH_IO_DGREAT:
		return ">>";
	case LSH_IO_LESSAND:
		return "<&";
	case LSH_IO_GREATAND:
		return ">&";
	case LSH_IO_LESSGREAT:
		return "<>";
	case LSH_IO_DLESS:
		return "<<";
	case LSH_IO_DLESSDASH:
		return "<<-";
	}
	abort();
}

static void print_word_array(struct lsh_array *words, const char *prefix);

static void print_io_redirect(struct lsh_io_redirect *redir,
		const char *prefix) {
	printf("io_redirect\n");

	print_prefix(prefix, false);
	printf("io_number %d\n", redir->io_number);

	print_prefix(prefix, false);
	printf("op %s\n", io_redirect_op_str(redir->op));

	bool name_is_last = redir->here_document.len == 0;
	char sub_prefix[make_sub_prefix(prefix, name_is_last, NULL)];
	make_sub_prefix(prefix, name_is_last, sub_prefix);

	print_prefix(prefix, name_is_last);
	printf("name ─ ");
	print_word(redir->name, sub_prefix);

	if (redir->here_document.len > 0) {
		make_sub_prefix(prefix, true, sub_prefix);

		print_prefix(prefix, true);
		printf("here_document\n");
		print_word_array(&redir->here_document, sub_prefix);
	}
}

static void print_assignment(struct lsh_assignment *assign,
		const char *prefix) {
	printf("assignment\n");

	print_prefix(prefix, false);
	printf("name %s\n", assign->name);

	char sub_prefix[make_sub_prefix(prefix, true, NULL)];
	make_sub_prefix(prefix, true, sub_prefix);

	print_prefix(prefix, true);
	printf("value ─ ");
	print_word(assign->value, sub_prefix);
}

static void print_simple_command(struct lsh_simple_command *cmd,
		const char *prefix) {
	printf("simple_command\n");

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];

	if (cmd->name != NULL) {
		bool last = cmd->arguments.len == 0 && cmd->io_redirects.len == 0
			&& cmd->assignments.len == 0;
		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		printf("name ─ ");
		print_word(cmd->name, sub_prefix);
	}

	for (size_t i = 0; i < cmd->arguments.len; ++i) {
		struct lsh_word *arg = cmd->arguments.data[i];
		bool last = i == cmd->arguments.len - 1 && cmd->io_redirects.len == 0
			&& cmd->assignments.len == 0;

		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		printf("argument %zu ─ ", i + 1);
		print_word(arg, sub_prefix);
	}

	for (size_t i = 0; i < cmd->io_redirects.len; ++i) {
		struct lsh_io_redirect *redir = cmd->io_redirects.data[i];
		bool last = i == cmd->io_redirects.len - 1 && cmd->assignments.len == 0;

		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_io_redirect(redir, sub_prefix);
	}

	for (size_t i = 0; i < cmd->assignments.len; ++i) {
		struct lsh_assignment *assign = cmd->assignments.data[i];
		bool last = i == cmd->assignments.len - 1;

		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_assignment(assign, sub_prefix);
	}
}

static void print_command_list(struct lsh_command_list *l, const char *prefix);

static void print_command_list_array(struct lsh_array *array,
		const char *prefix) {
	for (size_t i = 0; i < array->len; ++i) {
		struct lsh_command_list *l = array->data[i];
		bool last = i == array->len - 1;

		char sub_prefix[make_sub_prefix(prefix, last, NULL)];
		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_command_list(l, sub_prefix);
	}
}

static void print_command(struct lsh_command *cmd, const char *prefix);

static void print_if_clause(struct lsh_if_clause *ic, const char *prefix) {
	printf("if_clause\n");

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];
	make_sub_prefix(prefix, false, sub_prefix);

	print_prefix(prefix, false);
	printf("condition\n");
	print_command_list_array(&ic->condition, sub_prefix);

	bool last = ic->else_part == NULL;
	make_sub_prefix(prefix, last, sub_prefix);

	print_prefix(prefix, last);
	printf("body\n");
	print_command_list_array(&ic->body, sub_prefix);

	if (ic->else_part != NULL) {
		make_sub_prefix(prefix, true, sub_prefix);

		print_prefix(prefix, true);
		printf("else_part ─ ");
		print_command(ic->else_part, sub_prefix);
	}
}

static void print_word_array(struct lsh_array *words, const char *prefix) {
	for (size_t i = 0; i < words->len; ++i) {
		struct lsh_word *word = words->data[i];
		bool last = i == words->len - 1;

		char sub_prefix[make_sub_prefix(prefix, last, NULL)];
		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_word(word, sub_prefix);
	}
}

static void print_for_clause(struct lsh_for_clause *fc, const char *prefix) {
	printf("for_clause\n");

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];
	make_sub_prefix(prefix, false, sub_prefix);

	print_prefix(prefix, false);
	printf("name %s\n", fc->name);

	if (fc->in) {
		print_prefix(prefix, false);
		printf("in\n");
		print_word_array(&fc->word_list, sub_prefix);
	}

	make_sub_prefix(prefix, true, sub_prefix);

	print_prefix(prefix, true);
	printf("body\n");
	print_command_list_array(&fc->body, sub_prefix);
}

static const char *loop_type_str(enum lsh_loop_type type) {
	switch (type) {
	case LSH_LOOP_UNTIL:
		return "until";
	case LSH_LOOP_WHILE:
		return "while";
	}
	abort();
}

static void print_loop_clause(struct lsh_loop_clause *lc, const char *prefix) {
	printf("loop_clause %s\n", loop_type_str(lc->type));

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];
	make_sub_prefix(prefix, false, sub_prefix);

	print_prefix(prefix, false);
	printf("condition\n");
	print_command_list_array(&lc->condition, sub_prefix);

	make_sub_prefix(prefix, true, sub_prefix);

	print_prefix(prefix, true);
	printf("body\n");
	print_command_list_array(&lc->body, sub_prefix);
}

static void print_case_item(struct lsh_case_item *item, const char *prefix) {
	printf("case_item\n");

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];
	make_sub_prefix(prefix, false, sub_prefix);

	print_prefix(prefix, false);
	printf("patterns\n");
	print_word_array(&item->patterns, sub_prefix);

	make_sub_prefix(prefix, true, sub_prefix);

	print_prefix(prefix, true);
	printf("body\n");
	print_command_list_array(&item->body, sub_prefix);
}

static void print_case_item_array(struct lsh_array *items,
		const char *prefix) {
	for (size_t i = 0; i < items->len; ++i) {
		struct lsh_case_item *item = items->data[i];
		bool last = i == items->len - 1;

		char sub_prefix[make_sub_prefix(prefix, last, NULL)];
		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_case_item(item, sub_prefix);
	}
}

static void print_case_clause(struct lsh_case_clause *cc, const char *prefix) {
	printf("case_clause\n");

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];
	make_sub_prefix(prefix, false, sub_prefix);

	print_prefix(prefix, false);
	printf("word ─ ");
	print_word(cc->word, sub_prefix);

	make_sub_prefix(prefix, true, sub_prefix);

	print_prefix(prefix, true);
	printf("items\n");
	print_case_item_array(&cc->items, sub_prefix);
}

static void print_function_definition(struct lsh_function_definition *fd,
		const char *prefix) {
	printf("function_definition %s ─ ", fd->name);
	print_command(fd->body, prefix);
	
}

static void print_command(struct lsh_command *cmd, const char *prefix) {
	switch (cmd->type) {
	case LSH_SIMPLE_COMMAND:;
		struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);
		print_simple_command(sc, prefix);
		break;
	case LSH_BRACE_GROUP:;
		struct lsh_brace_group *bg = lsh_command_get_brace_group(cmd);
		printf("brace_group\n");
		print_command_list_array(&bg->body, prefix);
		break;
	case LSH_SUBSHELL:;
		struct lsh_subshell *s = lsh_command_get_subshell(cmd);
		printf("subshell\n");
		print_command_list_array(&s->body, prefix);
		break;
	case LSH_IF_CLAUSE:;
		struct lsh_if_clause *ic = lsh_command_get_if_clause(cmd);
		print_if_clause(ic, prefix);
		break;
	case LSH_FOR_CLAUSE:;
		struct lsh_for_clause *fc = lsh_command_get_for_clause(cmd);
		print_for_clause(fc, prefix);
		break;
	case LSH_LOOP_CLAUSE:;
		struct lsh_loop_clause *lc = lsh_command_get_loop_clause(cmd);
		print_loop_clause(lc, prefix);
		break;
	case LSH_CASE_CLAUSE:;
		struct lsh_case_clause *cc = lsh_command_get_case_clause(cmd);
		print_case_clause(cc, prefix);
		break;
	case LSH_FUNCTION_DEFINITION:;
		struct lsh_function_definition *fd =
			lsh_command_get_function_definition(cmd);
		print_function_definition(fd, prefix);
		break;
	}
}

static void print_pipeline(struct lsh_pipeline *pl, const char *prefix) {
	printf("pipeline%s\n", pl->bang ? " !" : "");

	for (size_t i = 0; i < pl->commands.len; ++i) {
		struct lsh_command *cmd = pl->commands.data[i];
		bool last = i == pl->commands.len - 1;

		char sub_prefix[make_sub_prefix(prefix, last, NULL)];
		make_sub_prefix(prefix, last, sub_prefix);

		print_prefix(prefix, last);
		print_command(cmd, sub_prefix);
	}
}

static const char *binop_type_str(enum lsh_binop_type type) {
	switch (type) {
	case LSH_BINOP_AND:
		return "&&";
	case LSH_BINOP_OR:
		return "||";
	}
	return NULL;
}

static void print_and_or_list(struct lsh_and_or_list *and_or_list, const char *prefix);

static void print_binop(struct lsh_binop *binop, const char *prefix) {
	printf("binop %s\n", binop_type_str(binop->type));

	char sub_prefix[make_sub_prefix(prefix, false, NULL)];

	make_sub_prefix(prefix, false, sub_prefix);
	print_prefix(prefix, false);
	print_and_or_list(binop->left, sub_prefix);

	make_sub_prefix(prefix, true, sub_prefix);
	print_prefix(prefix, true);
	print_and_or_list(binop->right, sub_prefix);
}

static void print_and_or_list(struct lsh_and_or_list *and_or_list, const char *prefix) {
	switch (and_or_list->type) {
	case LSH_AND_OR_LIST_PIPELINE:;
		struct lsh_pipeline *pl = lsh_and_or_list_get_pipeline(and_or_list);
		print_pipeline(pl, prefix);
		break;
	case LSH_AND_OR_LIST_BINOP:;
		struct lsh_binop *binop = lsh_and_or_list_get_binop(and_or_list);
		print_binop(binop, prefix);
		break;
	}
}

static void print_command_list(struct lsh_command_list *list,
		const char *prefix) {
	printf("command_list%s ─ ", list->ampersand ? " &" : "");

	print_and_or_list(list->and_or_list, prefix);
}

static void print_program(struct lsh_program *prog, const char *prefix) {
	printf("program\n");

	print_command_list_array(&prog->body, prefix);
}

void lsh_program_print(struct lsh_program *prog) {
	print_program(prog, "");
}
