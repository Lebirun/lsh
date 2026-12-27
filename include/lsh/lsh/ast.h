#ifndef LSH_PUBLIC_AST_H
#define LSH_PUBLIC_AST_H

#include <lsh/array.h>
#include <stdbool.h>


struct lsh_position {
	size_t offset; 
	int line; 
	int column; 
};


struct lsh_range {
	struct lsh_position begin, end;
};

enum lsh_node_type {
	LSH_NODE_PROGRAM,
	LSH_NODE_COMMAND_LIST,
	LSH_NODE_AND_OR_LIST,
	LSH_NODE_COMMAND,
	LSH_NODE_WORD,
};

struct lsh_node {
	enum lsh_node_type type;
};

enum lsh_word_type {
	LSH_WORD_STRING,
	LSH_WORD_PARAMETER,
	LSH_WORD_COMMAND,
	LSH_WORD_ARITHMETIC,
	LSH_WORD_LIST,
};


struct lsh_word {
	struct lsh_node node;
	enum lsh_word_type type;
};


struct lsh_word_string {
	struct lsh_word word;
	char *str;
	bool single_quoted;

	
	
	bool split_fields;

	struct lsh_range range;
};

enum lsh_word_parameter_op {
	LSH_PARAM_NONE,
	LSH_PARAM_MINUS,
	LSH_PARAM_EQUAL,
	LSH_PARAM_QMARK,
	LSH_PARAM_PLUS,
	LSH_PARAM_LEADING_HASH,
	LSH_PARAM_PERCENT,
	LSH_PARAM_DPERCENT,
	LSH_PARAM_HASH,
	LSH_PARAM_DHASH,
};


struct lsh_word_parameter {
	struct lsh_word word;
	char *name;
	enum lsh_word_parameter_op op;
	bool colon; 
	struct lsh_word *arg;

	struct lsh_position dollar_pos;
	struct lsh_range name_range;
	struct lsh_range op_range;
	struct lsh_position lbrace_pos, rbrace_pos;
};


struct lsh_word_command {
	struct lsh_word word;
	struct lsh_program *program;
	bool back_quoted;

	struct lsh_range range;
};


struct lsh_word_arithmetic {
	struct lsh_word word;
	struct lsh_word *body;
};


struct lsh_word_list {
	struct lsh_word word;
	struct lsh_array children;
	bool double_quoted;

	struct lsh_position lquote_pos, rquote_pos;
};

enum lsh_io_redirect_op {
	LSH_IO_LESS,
	LSH_IO_GREAT,
	LSH_IO_CLOBBER,
	LSH_IO_DGREAT,
	LSH_IO_LESSAND,
	LSH_IO_GREATAND,
	LSH_IO_LESSGREAT,
	LSH_IO_DLESS,
	LSH_IO_DLESSDASH,
};


struct lsh_io_redirect {
	int io_number; 
	enum lsh_io_redirect_op op;
	struct lsh_word *name;
	struct lsh_array here_document;

	struct lsh_position io_number_pos;
	struct lsh_range op_range;
};


struct lsh_assignment {
	char *name;
	struct lsh_word *value;

	struct lsh_range name_range;
	struct lsh_position equal_pos;
};

enum lsh_command_type {
	LSH_SIMPLE_COMMAND,
	LSH_BRACE_GROUP,
	LSH_SUBSHELL,
	LSH_IF_CLAUSE,
	LSH_FOR_CLAUSE,
	LSH_LOOP_CLAUSE,
	LSH_CASE_CLAUSE,
	LSH_FUNCTION_DEFINITION,
};


struct lsh_command {
	struct lsh_node node;
	enum lsh_command_type type;
};


struct lsh_simple_command {
	struct lsh_command command;
	struct lsh_word *name;
	struct lsh_array arguments;
	struct lsh_array io_redirects;
	struct lsh_array assignments;
};


struct lsh_brace_group {
	struct lsh_command command;
	struct lsh_array body;

	struct lsh_position lbrace_pos, rbrace_pos;
};


struct lsh_subshell {
	struct lsh_command command;
	struct lsh_array body;

	struct lsh_position lparen_pos, rparen_pos;
};


struct lsh_if_clause {
	struct lsh_command command;
	struct lsh_array condition;
	struct lsh_array body;
	struct lsh_command *else_part;

	struct lsh_range if_range;
	struct lsh_range then_range, fi_range;
	struct lsh_range else_range;
};


struct lsh_for_clause {
	struct lsh_command command;
	char *name;
	bool in;
	struct lsh_array word_list;
	struct lsh_array body;

	struct lsh_range for_range, name_range, do_range, done_range;
	struct lsh_range in_range;
};

enum lsh_loop_type {
	LSH_LOOP_WHILE,
	LSH_LOOP_UNTIL,
};


struct lsh_loop_clause {
	struct lsh_command command;
	enum lsh_loop_type type;
	struct lsh_array condition;
	struct lsh_array body;

	struct lsh_range while_until_range;
	struct lsh_range do_range, done_range;
};


struct lsh_case_item {
	struct lsh_array patterns;
	struct lsh_array body;

	struct lsh_position lparen_pos;
	
	struct lsh_position rparen_pos;
	struct lsh_range dsemi_range;
};


struct lsh_case_clause {
	struct lsh_command command;
	struct lsh_word *word;
	struct lsh_array items;

	struct lsh_range case_range, in_range, esac_range;
};


struct lsh_function_definition {
	struct lsh_command command;
	char *name;
	struct lsh_command *body;
	struct lsh_array io_redirects;

	struct lsh_range name_range;
	struct lsh_position lparen_pos, rparen_pos;
};

enum lsh_and_or_list_type {
	LSH_AND_OR_LIST_PIPELINE,
	LSH_AND_OR_LIST_BINOP,
};


struct lsh_and_or_list {
	struct lsh_node node;
	enum lsh_and_or_list_type type;
};


struct lsh_pipeline {
	struct lsh_and_or_list and_or_list;
	struct lsh_array commands;
	bool bang; 

	struct lsh_position bang_pos;
	
};

enum lsh_binop_type {
	LSH_BINOP_AND,
	LSH_BINOP_OR,
};


struct lsh_binop {
	struct lsh_and_or_list and_or_list;
	enum lsh_binop_type type;
	struct lsh_and_or_list *left, *right;

	struct lsh_range op_range;
};


struct lsh_command_list {
	struct lsh_node node;
	struct lsh_and_or_list *and_or_list;
	bool ampersand; 

	struct lsh_position separator_pos;
};


struct lsh_program {
	struct lsh_node node;
	struct lsh_array body;
};

typedef void (*lsh_node_iterator_func)(struct lsh_node *node,
	void *user_data);

bool lsh_position_valid(const struct lsh_position *pos);
bool lsh_range_valid(const struct lsh_range *range);

struct lsh_word_string *lsh_word_string_create(char *str,
	bool single_quoted);
struct lsh_word_parameter *lsh_word_parameter_create(char *name,
	enum lsh_word_parameter_op op, bool colon, struct lsh_word *arg);
struct lsh_word_command *lsh_word_command_create(struct lsh_program *prog,
	bool back_quoted);
struct lsh_word_arithmetic *lsh_word_arithmetic_create(
	struct lsh_word *body);
struct lsh_word_list *lsh_word_list_create(struct lsh_array *children,
	bool double_quoted);
struct lsh_simple_command *lsh_simple_command_create(struct lsh_word *name,
	struct lsh_array *arguments, struct lsh_array *io_redirects,
	struct lsh_array *assignments);
struct lsh_brace_group *lsh_brace_group_create(struct lsh_array *body);
struct lsh_subshell *lsh_subshell_create(struct lsh_array *body);
struct lsh_if_clause *lsh_if_clause_create(struct lsh_array *condition,
	struct lsh_array *body, struct lsh_command *else_part);
struct lsh_for_clause *lsh_for_clause_create(char *name, bool in,
	struct lsh_array *word_list, struct lsh_array *body);
struct lsh_loop_clause *lsh_loop_clause_create(enum lsh_loop_type type,
	struct lsh_array *condition, struct lsh_array *body);
struct lsh_case_clause *lsh_case_clause_create(struct lsh_word *word,
	struct lsh_array *items);
struct lsh_function_definition *lsh_function_definition_create(char *name,
	struct lsh_command *body, struct lsh_array *io_redirects);
struct lsh_pipeline *lsh_pipeline_create(struct lsh_array *commands,
	bool bang);
struct lsh_binop *lsh_binop_create(enum lsh_binop_type type,
	struct lsh_and_or_list *left, struct lsh_and_or_list *right);
struct lsh_command_list *lsh_command_list_create(void);
struct lsh_program *lsh_program_create(void);

void lsh_node_destroy(struct lsh_node *node);
void lsh_word_destroy(struct lsh_word *word);
void lsh_io_redirect_destroy(struct lsh_io_redirect *redir);
void lsh_assignment_destroy(struct lsh_assignment *assign);
void lsh_command_destroy(struct lsh_command *cmd);
void lsh_and_or_list_destroy(struct lsh_and_or_list *and_or_list);
void lsh_command_list_destroy(struct lsh_command_list *l);
void lsh_program_destroy(struct lsh_program *prog);

struct lsh_word *lsh_node_get_word(const struct lsh_node *node);
struct lsh_command *lsh_node_get_command(const struct lsh_node *node);
struct lsh_and_or_list *lsh_node_get_and_or_list(
	const struct lsh_node *node);
struct lsh_command_list *lsh_node_get_command_list(
	const struct lsh_node *node);
struct lsh_program *lsh_node_get_program(const struct lsh_node *node);

struct lsh_word_string *lsh_word_get_string(const struct lsh_word *word);
struct lsh_word_parameter *lsh_word_get_parameter(
	const struct lsh_word *word);
struct lsh_word_command *lsh_word_get_command(const struct lsh_word *word);
struct lsh_word_arithmetic *lsh_word_get_arithmetic(
	const struct lsh_word *word);
struct lsh_word_list *lsh_word_get_list(const struct lsh_word *word);

struct lsh_simple_command *lsh_command_get_simple_command(
	const struct lsh_command *cmd);
struct lsh_brace_group *lsh_command_get_brace_group(
	const struct lsh_command *cmd);
struct lsh_subshell *lsh_command_get_subshell(
	const struct lsh_command *cmd);
struct lsh_if_clause *lsh_command_get_if_clause(
	const struct lsh_command *cmd);
struct lsh_for_clause *lsh_command_get_for_clause(
	const struct lsh_command *cmd);
struct lsh_loop_clause *lsh_command_get_loop_clause(
	const struct lsh_command *cmd);
struct lsh_case_clause *lsh_command_get_case_clause(
	const struct lsh_command *cmd);
struct lsh_function_definition *lsh_command_get_function_definition(
	const struct lsh_command *cmd);

struct lsh_pipeline *lsh_and_or_list_get_pipeline(
	const struct lsh_and_or_list *and_or_list);
struct lsh_binop *lsh_and_or_list_get_binop(
	const struct lsh_and_or_list *and_or_list);

void lsh_node_for_each(struct lsh_node *node,
	lsh_node_iterator_func iterator, void *user_data);

void lsh_word_range(struct lsh_word *word, struct lsh_position *begin,
	struct lsh_position *end);
void lsh_command_range(struct lsh_command *cmd, struct lsh_position *begin,
	struct lsh_position *end);
char *lsh_word_str(const struct lsh_word *word);
char *lsh_node_format(struct lsh_node *node);
void lsh_program_print(struct lsh_program *prog);

struct lsh_node *lsh_node_copy(const struct lsh_node *node);
struct lsh_word *lsh_word_copy(const struct lsh_word *word);
struct lsh_io_redirect *lsh_io_redirect_copy(
	const struct lsh_io_redirect *redir);
struct lsh_assignment *lsh_assignment_copy(
	const struct lsh_assignment *assign);
struct lsh_command *lsh_command_copy(const struct lsh_command *cmd);
struct lsh_and_or_list *lsh_and_or_list_copy(
	const struct lsh_and_or_list *and_or_list);
struct lsh_command_list *lsh_command_list_copy(
	const struct lsh_command_list *l);
struct lsh_program *lsh_program_copy(const struct lsh_program *prog);

#endif
