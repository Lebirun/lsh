#include <assert.h>
#include <lsh/shell.h>
#include <stdlib.h>

static bool run_variable(struct lsh_state *state, const char *name, long *val,
		uint32_t *attribs) {
	const char *str = lsh_env_get(state, name, attribs);
	if (str == NULL) {
		if ((state->options & LSH_OPT_NOUNSET)) {
			fprintf(stderr, "%s: %s: unbound variable\n",
					state->frame->argv[0], name);
			return false;
		}
		*val = 0; 
	} else {
		char *end;
		*val = strtod(str, &end);
		if (end == str || end[0] != '\0') {
			fprintf(stderr, "%s: %s: not a number: %s\n",
					state->frame->argv[0], name, str);
			return false;
		}
	}
	return true;
}

static bool run_arithm_binop(struct lsh_state *state,
		struct lsh_arithm_binop *binop, long *result) {
	long left, right;
	if (!lsh_run_arithm_expr(state, binop->left, &left)) {
		return false;
	}
	if (!lsh_run_arithm_expr(state, binop->right, &right)) {
		return false;
	}
	switch (binop->type) {
	case LSH_ARITHM_BINOP_ASTERISK:
		*result = left * right;
		return true;
	case LSH_ARITHM_BINOP_SLASH:
		if (right == 0) {
			fprintf(stderr, "%s: division by zero: %ld/%ld\n",
				state->frame->argv[0], left, right);
			return false;
		}
		*result = left / right;
		return true;
	case LSH_ARITHM_BINOP_PERCENT:
		if (right == 0) {
			fprintf(stderr, "%s: division by zero: %ld%%%ld\n",
				state->frame->argv[0], left, right);
			return false;
		}
		*result = left % right;
		return true;
	case LSH_ARITHM_BINOP_PLUS:
		*result = left + right;
		return true;
	case LSH_ARITHM_BINOP_MINUS:
		*result = left - right;
		return true;
	case LSH_ARITHM_BINOP_DLESS:
		*result = left << right;
		return true;
	case LSH_ARITHM_BINOP_DGREAT:
		*result = left >> right;
		return true;
	case LSH_ARITHM_BINOP_LESS:
		*result = left < right;
		return true;
	case LSH_ARITHM_BINOP_LESSEQ:
		*result = left <= right;
		return true;
	case LSH_ARITHM_BINOP_GREAT:
		*result = left > right;
		return true;
	case LSH_ARITHM_BINOP_GREATEQ:
		*result = left >= right;
		return true;
	case LSH_ARITHM_BINOP_DEQ:
		*result = left == right;
		return true;
	case LSH_ARITHM_BINOP_BANGEQ:
		*result = left != right;
		return true;
	case LSH_ARITHM_BINOP_AND:
		*result = left & right;
		return true;
	case LSH_ARITHM_BINOP_CIRC:
		*result = left ^ right;
		return true;
	case LSH_ARITHM_BINOP_OR:
		*result = left | right;
		return true;
	case LSH_ARITHM_BINOP_DAND:
		*result = left && right;
		return true;
	case LSH_ARITHM_BINOP_DOR:
		*result = left || right;
		return true;
	}
	abort(); 
}

static bool run_arithm_unop(struct lsh_state *state,
		struct lsh_arithm_unop *unop, long *result) {
	long val;
	if (!lsh_run_arithm_expr(state, unop->body, &val)) {
		return false;
	}
	switch (unop->type) {
	case LSH_ARITHM_UNOP_PLUS:;
		
		return true;
	case LSH_ARITHM_UNOP_MINUS:;
		*result = -val;
		return true;
	case LSH_ARITHM_UNOP_TILDE:;
		*result = ~val;
		return true;
	case LSH_ARITHM_UNOP_BANG:;
		*result = !val;
		return true;
	}
	abort(); 
}

static bool run_arithm_cond(struct lsh_state *state,
		struct lsh_arithm_cond *cond, long *result) {
	long condition;
	if (!lsh_run_arithm_expr(state, cond->condition, &condition)) {
		return false;
	}
	if (condition) {
		if (!lsh_run_arithm_expr(state, cond->body, result)) {
			return false;
		}
	} else {
		if (!lsh_run_arithm_expr(state, cond->else_part, result)) {
			return false;
		}
	}
	return true;
}

static long run_arithm_assign_op(enum lsh_arithm_assign_op op,
		long cur, long val, long *result) {
	switch (op) {
	case LSH_ARITHM_ASSIGN_NONE:
		*result = val;
		return true;
	case LSH_ARITHM_ASSIGN_ASTERISK:
		*result = cur * val;
		return true;
	case LSH_ARITHM_ASSIGN_SLASH:
		if (val == 0) {
			fprintf(stderr, "division by zero: %ld/%ld\n", cur, val);
			return false;
		}
		*result = cur / val;
		return true;
	case LSH_ARITHM_ASSIGN_PERCENT:
		if (val == 0) {
			fprintf(stderr, "division by zero: %ld%%%ld\n", cur, val);
			return false;
		}
		*result = cur % val;
		return true;
	case LSH_ARITHM_ASSIGN_PLUS:
		*result = cur + val;
		return true;
	case LSH_ARITHM_ASSIGN_MINUS:
		*result = cur - val;
		return true;
	case LSH_ARITHM_ASSIGN_DLESS:
		*result = cur << val;
		return true;
	case LSH_ARITHM_ASSIGN_DGREAT:
		*result = cur >> val;
		return true;
	case LSH_ARITHM_ASSIGN_AND:
		*result = cur & val;
		return true;
	case LSH_ARITHM_ASSIGN_CIRC:
		*result = cur ^ val;
		return true;
	case LSH_ARITHM_ASSIGN_OR:
		*result = cur | val;
		return true;
	}
	abort();
}

static bool run_arithm_assign(struct lsh_state *state,
		struct lsh_arithm_assign *assign, long *result) {
	long val;
	if (!lsh_run_arithm_expr(state, assign->value, &val)) {
		return false;
	}
	long cur = 0;
	uint32_t attribs = LSH_VAR_ATTRIB_NONE;
	if (assign->op != LSH_ARITHM_ASSIGN_NONE) {
		if (!run_variable(state, assign->name, &cur, &attribs)) {
			return false;
		}
	}
	if (!run_arithm_assign_op(assign->op, cur, val, result)) {
		return false;
	}

	char buf[32];
	snprintf(buf, sizeof(buf), "%ld", *result);
	lsh_env_set(state, assign->name, buf, attribs);

	return true;
}

bool lsh_run_arithm_expr(struct lsh_state *state,
		struct lsh_arithm_expr *expr, long *result) {
	switch (expr->type) {
	case LSH_ARITHM_LITERAL:;
		struct lsh_arithm_literal *literal =
			(struct lsh_arithm_literal *)expr;
		*result = literal->value;
		return true;
	case LSH_ARITHM_VARIABLE:;
		struct lsh_arithm_variable *variable =
			(struct lsh_arithm_variable *)expr;
		return run_variable(state, variable->name, result, NULL);
	case LSH_ARITHM_BINOP:;
		struct lsh_arithm_binop *binop =
			(struct lsh_arithm_binop *)expr;
		return run_arithm_binop(state, binop, result);
	case LSH_ARITHM_UNOP:;
		struct lsh_arithm_unop *unop =
			(struct lsh_arithm_unop *)expr;
		return run_arithm_unop(state, unop, result);
	case LSH_ARITHM_COND:;
		struct lsh_arithm_cond *cond =
			(struct lsh_arithm_cond *)expr;
		return run_arithm_cond(state, cond, result);
	case LSH_ARITHM_ASSIGN:;
		struct lsh_arithm_assign *assign =
			(struct lsh_arithm_assign *)expr;
		return run_arithm_assign(state, assign, result);
	}
	abort();
}
