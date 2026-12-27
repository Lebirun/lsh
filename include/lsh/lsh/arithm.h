#ifndef LSH_PUBLIC_AST_ARITHM_H
#define LSH_PUBLIC_AST_ARITHM_H

enum lsh_arithm_expr_type {
	LSH_ARITHM_LITERAL,
	LSH_ARITHM_VARIABLE,
	LSH_ARITHM_UNOP,
	LSH_ARITHM_BINOP,
	LSH_ARITHM_COND,
	LSH_ARITHM_ASSIGN,
};


struct lsh_arithm_expr {
	enum lsh_arithm_expr_type type;
};

struct lsh_arithm_literal {
	struct lsh_arithm_expr expr;
	long value;
};

struct lsh_arithm_variable {
	struct lsh_arithm_expr expr;
	char *name;
};

enum lsh_arithm_unop_type {
	LSH_ARITHM_UNOP_PLUS,
	LSH_ARITHM_UNOP_MINUS,
	LSH_ARITHM_UNOP_TILDE,
	LSH_ARITHM_UNOP_BANG,
};

struct lsh_arithm_unop {
	struct lsh_arithm_expr expr;
	enum lsh_arithm_unop_type type;
	struct lsh_arithm_expr *body;
};

enum lsh_arithm_binop_type {
	LSH_ARITHM_BINOP_ASTERISK,
	LSH_ARITHM_BINOP_SLASH,
	LSH_ARITHM_BINOP_PERCENT,
	LSH_ARITHM_BINOP_PLUS,
	LSH_ARITHM_BINOP_MINUS,
	LSH_ARITHM_BINOP_DLESS,
	LSH_ARITHM_BINOP_DGREAT,
	LSH_ARITHM_BINOP_LESS,
	LSH_ARITHM_BINOP_LESSEQ,
	LSH_ARITHM_BINOP_GREAT,
	LSH_ARITHM_BINOP_GREATEQ,
	LSH_ARITHM_BINOP_DEQ,
	LSH_ARITHM_BINOP_BANGEQ,
	LSH_ARITHM_BINOP_AND,
	LSH_ARITHM_BINOP_CIRC,
	LSH_ARITHM_BINOP_OR,
	LSH_ARITHM_BINOP_DAND,
	LSH_ARITHM_BINOP_DOR,
};

struct lsh_arithm_binop {
	struct lsh_arithm_expr expr;
	enum lsh_arithm_binop_type type;
	struct lsh_arithm_expr *left, *right;
};

struct lsh_arithm_cond {
	struct lsh_arithm_expr expr;
	struct lsh_arithm_expr *condition, *body, *else_part;
};

enum lsh_arithm_assign_op {
	LSH_ARITHM_ASSIGN_NONE,
	LSH_ARITHM_ASSIGN_ASTERISK,
	LSH_ARITHM_ASSIGN_SLASH,
	LSH_ARITHM_ASSIGN_PERCENT,
	LSH_ARITHM_ASSIGN_PLUS,
	LSH_ARITHM_ASSIGN_MINUS,
	LSH_ARITHM_ASSIGN_DLESS,
	LSH_ARITHM_ASSIGN_DGREAT,
	LSH_ARITHM_ASSIGN_AND,
	LSH_ARITHM_ASSIGN_CIRC,
	LSH_ARITHM_ASSIGN_OR,
};

struct lsh_arithm_assign {
	struct lsh_arithm_expr expr;
	enum lsh_arithm_assign_op op;
	char *name;
	struct lsh_arithm_expr *value;
};

void lsh_arithm_expr_destroy(struct lsh_arithm_expr *expr);
struct lsh_arithm_literal *lsh_arithm_literal_create(long value);
struct lsh_arithm_variable *lsh_arithm_variable_create(char *name);
struct lsh_arithm_unop *lsh_arithm_unop_create(
	enum lsh_arithm_unop_type type, struct lsh_arithm_expr *body);
struct lsh_arithm_binop *lsh_arithm_binop_create(
	enum lsh_arithm_binop_type type, struct lsh_arithm_expr *left,
	struct lsh_arithm_expr *right);
struct lsh_arithm_cond *lsh_arithm_cond_create(
	struct lsh_arithm_expr *condition, struct lsh_arithm_expr *body,
	struct lsh_arithm_expr *else_part);
struct lsh_arithm_assign *lsh_arithm_assign_create(
	enum lsh_arithm_assign_op op, char *name,
	struct lsh_arithm_expr *value);
struct lsh_arithm_literal *lsh_arithm_expr_get_literal(
	const struct lsh_arithm_expr *expr);
struct lsh_arithm_variable *lsh_arithm_expr_get_variable(
	const struct lsh_arithm_expr *expr);
struct lsh_arithm_unop *lsh_arithm_expr_get_unop(
	const struct lsh_arithm_expr *expr);
struct lsh_arithm_binop *lsh_arithm_expr_get_binop(
	const struct lsh_arithm_expr *expr);
struct lsh_arithm_cond *lsh_arithm_expr_get_cond(
	const struct lsh_arithm_expr *expr);
struct lsh_arithm_assign *lsh_arithm_expr_get_assign(
	const struct lsh_arithm_expr *expr);

#endif
