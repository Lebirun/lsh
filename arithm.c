#include <assert.h>
#include <lsh/arithm.h>
#include <lsh/ast.h>
#include <stdlib.h>

void lsh_arithm_expr_destroy(struct lsh_arithm_expr *expr) {
	if (expr == NULL) {
		return;
	}
	switch (expr->type) {
	case LSH_ARITHM_LITERAL:;
		struct lsh_arithm_literal *al = lsh_arithm_expr_get_literal(expr);
		free(al);
		return;
	case LSH_ARITHM_VARIABLE:;
		struct lsh_arithm_variable *av = lsh_arithm_expr_get_variable(expr);
		free(av->name);
		free(av);
		return;
	case LSH_ARITHM_UNOP:;
		struct lsh_arithm_unop *au = lsh_arithm_expr_get_unop(expr);
		lsh_arithm_expr_destroy(au->body);
		free(au);
		return;
	case LSH_ARITHM_BINOP:;
		struct lsh_arithm_binop *ab = lsh_arithm_expr_get_binop(expr);
		lsh_arithm_expr_destroy(ab->left);
		lsh_arithm_expr_destroy(ab->right);
		free(ab);
		return;
	case LSH_ARITHM_COND:;
		struct lsh_arithm_cond *ac = lsh_arithm_expr_get_cond(expr);
		lsh_arithm_expr_destroy(ac->condition);
		lsh_arithm_expr_destroy(ac->body);
		lsh_arithm_expr_destroy(ac->else_part);
		free(ac);
		return;
	case LSH_ARITHM_ASSIGN:;
		struct lsh_arithm_assign *aa = lsh_arithm_expr_get_assign(expr);
		free(aa->name);
		lsh_arithm_expr_destroy(aa->value);
		free(aa);
		return;
	}
	abort();
}

struct lsh_arithm_literal *lsh_arithm_literal_create(long value) {
	struct lsh_arithm_literal *al =
		calloc(1, sizeof(struct lsh_arithm_literal));
	if (al == NULL) {
		return NULL;
	}
	al->expr.type = LSH_ARITHM_LITERAL;
	al->value = value;
	return al;
}

struct lsh_arithm_variable *lsh_arithm_variable_create(char *name) {
	struct lsh_arithm_variable *av =
		calloc(1, sizeof(struct lsh_arithm_variable));
	if (av == NULL) {
		return NULL;
	}
	av->expr.type = LSH_ARITHM_VARIABLE;
	av->name = name;
	return av;
}

struct lsh_arithm_unop *lsh_arithm_unop_create(
		enum lsh_arithm_unop_type type, struct lsh_arithm_expr *body) {
	struct lsh_arithm_unop *au =
		calloc(1, sizeof(struct lsh_arithm_unop));
	if (au == NULL) {
		return NULL;
	}
	au->expr.type = LSH_ARITHM_UNOP;
	au->type = type;
	au->body = body;
	return au;
}

struct lsh_arithm_binop *lsh_arithm_binop_create(
		enum lsh_arithm_binop_type type, struct lsh_arithm_expr *left,
		struct lsh_arithm_expr *right) {
	struct lsh_arithm_binop *ab =
		calloc(1, sizeof(struct lsh_arithm_binop));
	if (ab == NULL) {
		return NULL;
	}
	ab->expr.type = LSH_ARITHM_BINOP;
	ab->type = type;
	ab->left = left;
	ab->right = right;
	return ab;
}

struct lsh_arithm_cond *lsh_arithm_cond_create(
		struct lsh_arithm_expr *condition, struct lsh_arithm_expr *body,
		struct lsh_arithm_expr *else_part) {
	struct lsh_arithm_cond *ac =
		calloc(1, sizeof(struct lsh_arithm_cond));
	if (ac == NULL) {
		return NULL;
	}
	ac->expr.type = LSH_ARITHM_COND;
	ac->condition = condition;
	ac->body = body;
	ac->else_part = else_part;
	return ac;
}

struct lsh_arithm_assign *lsh_arithm_assign_create(
		enum lsh_arithm_assign_op op, char *name,
		struct lsh_arithm_expr *value) {
	struct lsh_arithm_assign *aa =
		calloc(1, sizeof(struct lsh_arithm_assign));
	if (aa == NULL) {
		return NULL;
	}
	aa->expr.type = LSH_ARITHM_ASSIGN;
	aa->op = op;
	aa->name = name;
	aa->value = value;
	return aa;
}

struct lsh_arithm_literal *lsh_arithm_expr_get_literal(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_LITERAL);
	return (struct lsh_arithm_literal *)expr;
}

struct lsh_arithm_variable *lsh_arithm_expr_get_variable(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_VARIABLE);
	return (struct lsh_arithm_variable *)expr;
}

struct lsh_arithm_unop *lsh_arithm_expr_get_unop(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_UNOP);
	return (struct lsh_arithm_unop *)expr;
}

struct lsh_arithm_binop *lsh_arithm_expr_get_binop(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_BINOP);
	return (struct lsh_arithm_binop *)expr;
}

struct lsh_arithm_cond *lsh_arithm_expr_get_cond(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_COND);
	return (struct lsh_arithm_cond *)expr;
}

struct lsh_arithm_assign *lsh_arithm_expr_get_assign(
		const struct lsh_arithm_expr *expr) {
	assert(expr->type == LSH_ARITHM_ASSIGN);
	return (struct lsh_arithm_assign *)expr;
}
