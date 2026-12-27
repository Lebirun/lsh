#define _POSIX_C_SOURCE 200809L
#include <ctype.h>
#include <errno.h>
#include <lsh/arithm.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"

static bool parse_char(struct lsh_parser *parser, char c) {
	if (parser_peek_char(parser) != c) {
		return false;
	}
	parser_read_char(parser);
	return true;
}

static bool parse_whitespace(struct lsh_parser *parser) {
	if (!isspace(parser_peek_char(parser))) {
		return false;
	}
	parser_read_char(parser);
	return true;
}

static inline void consume_whitespace(struct lsh_parser *parser) {
	while (parse_whitespace(parser)) {
		
	}
}

static bool expect_char(struct lsh_parser *parser, char c) {
	if (parse_char(parser, c)) {
		return true;
	}
	char msg[128];
	snprintf(msg, sizeof(msg), "expected '%c'", c);
	parser_set_error(parser, msg);
	return false;
}

static bool parse_str(struct lsh_parser *parser, const char *str) {
	size_t len = strlen(str);
	size_t i;

	for (i = 0; i < len; ++i) {
		if (parser_peek(parser, NULL, i + 1) != i + 1 ||
				parser_data(parser)[i] != str[i]) {
			return false;
		}
	}

	parser_read(parser, NULL, len);
	return true;
}

static size_t peek_literal(struct lsh_parser *parser) {
	size_t i = 0;
	char c;

	while (parser_peek(parser, NULL, i + 1) == i + 1) {
		c = parser_data(parser)[i];
		
		if (!isdigit(c)) {
			break;
		}

		++i;
	}

	return i;
}

static struct lsh_arithm_literal *literal(struct lsh_parser *parser) {
	size_t len = peek_literal(parser);
	char *str;
	char *end;
	long value;

	if (len == 0) {
		return NULL;
	}

	str = strndup(parser_data(parser), len);
	if (str == NULL) {
		parser_set_error(parser, "failed to allocate literal");
		return NULL;
	}
	parser_read(parser, NULL, len);

	errno = 0;
	value = strtol(str, &end, 0);
	if (end[0] != '\0' || errno != 0) {
		free(str);
		parser_set_error(parser, "failed to parse literal");
		return NULL;
	}
	free(str);

	return lsh_arithm_literal_create(value);
}

static struct lsh_arithm_variable *variable(struct lsh_parser *parser) {
	size_t name_len = peek_name(parser, false);
	if (name_len == 0) {
		return NULL;
	}

	char *name = malloc(name_len + 1);
	parser_read(parser, name, name_len);
	name[name_len] = '\0';

	return lsh_arithm_variable_create(name);
}

static struct lsh_arithm_expr *arithm_expr(struct lsh_parser *parser);

static struct lsh_arithm_unop *unop(struct lsh_parser *parser) {
	enum lsh_arithm_unop_type type;
	switch (parser_peek_char(parser)) {
	case '+':
		type = LSH_ARITHM_UNOP_PLUS;
		break;
	case '-':
		type = LSH_ARITHM_UNOP_MINUS;
		break;
	case '~':
		type = LSH_ARITHM_UNOP_TILDE;
		break;
	case '!':
		type = LSH_ARITHM_UNOP_BANG;
		break;
	default:
		return NULL;
	}
	parser_read_char(parser);

	struct lsh_arithm_expr *body = arithm_expr(parser);
	if (body == NULL) {
		parser_set_error(parser,
			"expected an arithmetic expression after unary operator");
		return NULL;
	}

	return lsh_arithm_unop_create(type, body);
}

static struct lsh_arithm_expr *paren(struct lsh_parser *parser) {
	if (!parse_char(parser, '(')) {
		return NULL;
	}

	consume_whitespace(parser);
	struct lsh_arithm_expr *expr = arithm_expr(parser);
	
	

	if (!expect_char(parser, ')')) {
		lsh_arithm_expr_destroy(expr);
		return NULL;
	}

	return expr;
}

static struct lsh_arithm_expr *term(struct lsh_parser *parser) {
	struct lsh_arithm_expr *expr = paren(parser);
	if (expr != NULL) {
		return expr;
	}

	struct lsh_arithm_unop *au = unop(parser);
	if (au != NULL) {
		return &au->expr;
	}

	struct lsh_arithm_literal *al = literal(parser);
	if (al != NULL) {
		return &al->expr;
	}

	struct lsh_arithm_variable *av = variable(parser);
	if (av != NULL) {
		return &av->expr;
	}

	return NULL;
}

static struct lsh_arithm_expr *factor(struct lsh_parser *parser) {
	struct lsh_arithm_expr *expr = term(parser);
	if (expr == NULL) {
		return NULL;
	}

	
	while (true) {
		consume_whitespace(parser);
		enum lsh_arithm_binop_type type;
		if (parse_char(parser, '*')) {
			type = LSH_ARITHM_BINOP_ASTERISK;
		} else if (parse_char(parser, '/')) {
			type = LSH_ARITHM_BINOP_SLASH;
		} else if (parse_char(parser, '%')) {
			type = LSH_ARITHM_BINOP_PERCENT;
		} else {
			return expr;
		}
		consume_whitespace(parser);

		
		struct lsh_arithm_expr *right = term(parser);
		if (right == NULL) {
			parser_set_error(parser, "expected a term after *, / or % operator");
			return NULL;
		}

		struct lsh_arithm_binop *bo =
			lsh_arithm_binop_create(type, expr, right);
		expr = &bo->expr;
	}
}

static struct lsh_arithm_expr *addend(struct lsh_parser *parser) {
	struct lsh_arithm_expr *expr = factor(parser);
	if (expr == NULL) {
		return NULL;
	}

	
	while (true) {
		
		
		enum lsh_arithm_binop_type type;
		if (parse_char(parser, '+')) {
			type = LSH_ARITHM_BINOP_PLUS;
		} else if (parse_char(parser, '-')) {
			type = LSH_ARITHM_BINOP_MINUS;
		} else {
			return expr;
		}
		consume_whitespace(parser);

		
		struct lsh_arithm_expr *right = factor(parser);
		if (right == NULL) {
			parser_set_error(parser, "expected a factor after + or - operator");
			return NULL;
		}

		struct lsh_arithm_binop *bo =
			lsh_arithm_binop_create(type, expr, right);
		expr = &bo->expr;
	}
}

static struct lsh_arithm_expr *shift(struct lsh_parser *parser) {
	struct lsh_arithm_expr *left = addend(parser);
	if (left == NULL) {
		return NULL;
	}

	
	
	enum lsh_arithm_binop_type type;
	if (parse_str(parser, "<<")) {
		type = LSH_ARITHM_BINOP_DLESS;
	} else if (parse_str(parser, ">>")) {
		type = LSH_ARITHM_BINOP_DGREAT;
	} else {
		return left;
	}
	consume_whitespace(parser);

	struct lsh_arithm_expr *right = shift(parser);
	if (right == NULL) {
		lsh_arithm_expr_destroy(left);
		parser_set_error(parser, "expected a term");
		return NULL;
	}

	struct lsh_arithm_binop *bo = lsh_arithm_binop_create(type, left, right);
	return &bo->expr;
}

static struct lsh_arithm_expr *comp(struct lsh_parser *parser) {
	struct lsh_arithm_expr *left = shift(parser);
	if (left == NULL) {
		return NULL;
	}

	enum lsh_arithm_binop_type type;
	if (parse_str(parser, "<=")) {
		type = LSH_ARITHM_BINOP_LESSEQ;
	} else if (parse_char(parser, '<')) {
		type = LSH_ARITHM_BINOP_LESS;
	} else if (parse_str(parser, ">=")) {
		type = LSH_ARITHM_BINOP_GREATEQ;
	} else if (parse_char(parser, '>')) {
		type = LSH_ARITHM_BINOP_GREAT;
	} else {
		return left;
	}
	consume_whitespace(parser);

	struct lsh_arithm_expr *right = comp(parser);
	if (right == NULL) {
		lsh_arithm_expr_destroy(left);
		parser_set_error(parser, "expected a term");
		return NULL;
	}

	struct lsh_arithm_binop *bo = lsh_arithm_binop_create(type, left, right);
	return &bo->expr;
}

static struct lsh_arithm_expr *equal(struct lsh_parser *parser) {
	struct lsh_arithm_expr *left = comp(parser);
	if (left == NULL) {
		return NULL;
	}

	enum lsh_arithm_binop_type type;
	if (parse_str(parser, "==")) {
		type = LSH_ARITHM_BINOP_DEQ;
	} else if (parse_str(parser, "!=")) {
		type = LSH_ARITHM_BINOP_BANGEQ;
	} else {
		return left;
	}

	struct lsh_arithm_expr *right = equal(parser);
	if (right == NULL) {
		lsh_arithm_expr_destroy(left);
		parser_set_error(parser, "expected a term");
		return NULL;
	}

	struct lsh_arithm_binop *bo = lsh_arithm_binop_create(type, left, right);
	return &bo->expr;
}

static bool parse_binop(struct lsh_parser *parser, const char *str) {
	size_t len = strlen(str);
	size_t i;

	for (i = 0; i < len; ++i) {
		if (parser_peek(parser, NULL, i + 1) != i + 1 ||
				parser_data(parser)[i] != str[i]) {
			return false;
		}
	}

	
	if (parser_peek(parser, NULL, len + 1) != len + 1) {
		return false;
	}
	switch (parser_data(parser)[len]) {
	case '|':
	case '&':
		return false;
	}

	parser_read(parser, NULL, len);
	return true;
}

static struct lsh_arithm_expr *binop(struct lsh_parser *parser,
		enum lsh_arithm_binop_type type, const char *str,
		struct lsh_arithm_expr *(*term)(struct lsh_parser *parser)) {
	struct lsh_arithm_expr *left = term(parser);
	if (left == NULL) {
		return NULL;
	}
	if (!parse_binop(parser, str)) {
		return left;
	}
	consume_whitespace(parser);

	struct lsh_arithm_expr *right = binop(parser, type, str, term);
	if (right == NULL) {
		lsh_arithm_expr_destroy(left);
		parser_set_error(parser, "expected a term");
		return NULL;
	}

	struct lsh_arithm_binop *bo = lsh_arithm_binop_create(type, left, right);
	return &bo->expr;
}

static struct lsh_arithm_expr *bitwise_and(struct lsh_parser *parser) {
	return binop(parser, LSH_ARITHM_BINOP_AND, "&", equal);
}

static struct lsh_arithm_expr *bitwise_xor(struct lsh_parser *parser) {
	return binop(parser, LSH_ARITHM_BINOP_CIRC, "^", bitwise_and);
}

static struct lsh_arithm_expr *bitwise_or(struct lsh_parser *parser) {
	return binop(parser, LSH_ARITHM_BINOP_OR, "|", bitwise_xor);
}

static struct lsh_arithm_expr *logical_and(struct lsh_parser *parser) {
	return binop(parser, LSH_ARITHM_BINOP_DAND, "&&", bitwise_or);
}

static struct lsh_arithm_expr *logical_or(struct lsh_parser *parser) {
	return binop(parser, LSH_ARITHM_BINOP_DOR, "||", logical_and);
}

static struct lsh_arithm_expr *ternary(struct lsh_parser *parser) {
	struct lsh_arithm_expr *expr = logical_or(parser);
	if (expr == NULL) {
		return NULL;
	}
	if (!parse_char(parser, '?')) {
		return expr;
	}
	struct lsh_arithm_expr *condition = expr;

	struct lsh_arithm_expr *body = ternary(parser);
	if (body == NULL) {
		parser_set_error(parser, "expected a logical or term");
		goto error_body;
	}

	if (!expect_char(parser, ':')) {
		goto error_semi;
	}

	struct lsh_arithm_expr *else_part = ternary(parser);
	if (else_part == NULL) {
		parser_set_error(parser, "expected an or term");
		goto error_else_part;
	}

	struct lsh_arithm_cond *c =
		lsh_arithm_cond_create(condition, body, else_part);
	return &c->expr;

error_else_part:
error_semi:
	lsh_arithm_expr_destroy(body);
error_body:
	lsh_arithm_expr_destroy(condition);
	return NULL;
}

static bool peek_assign_op(struct lsh_parser *parser, size_t *offset,
		const char *str) {
	size_t len = strlen(str);
	size_t i;

	for (i = 0; i < len; ++i) {
		if (parser_peek(parser, NULL, *offset + i + 1) != *offset + i + 1 ||
				parser_data(parser)[*offset + i] != str[i]) {
			return false;
		}
	}

	*offset += len;
	return true;
}

static struct lsh_arithm_expr *assignment(struct lsh_parser *parser) {
	size_t name_len = peek_name(parser, false);
	if (name_len == 0) {
		return NULL;
	}

	enum lsh_arithm_assign_op op;
	size_t offset = name_len;
	if (peek_assign_op(parser, &offset, "=")) {
		op = LSH_ARITHM_ASSIGN_NONE;
	} else if (peek_assign_op(parser, &offset, "*=")) {
		op = LSH_ARITHM_ASSIGN_ASTERISK;
	} else if (peek_assign_op(parser, &offset, "/=")) {
		op = LSH_ARITHM_ASSIGN_SLASH;
	} else if (peek_assign_op(parser, &offset, "%=")) {
		op = LSH_ARITHM_ASSIGN_PERCENT;
	} else if (peek_assign_op(parser, &offset, "+=")) {
		op = LSH_ARITHM_ASSIGN_PLUS;
	} else if (peek_assign_op(parser, &offset, "-=")) {
		op = LSH_ARITHM_ASSIGN_MINUS;
	} else if (peek_assign_op(parser, &offset, "<<=")) {
		op = LSH_ARITHM_ASSIGN_DLESS;
	} else if (peek_assign_op(parser, &offset, ">>=")) {
		op = LSH_ARITHM_ASSIGN_DGREAT;
	} else if (peek_assign_op(parser, &offset, "&=")) {
		op = LSH_ARITHM_ASSIGN_AND;
	} else if (peek_assign_op(parser, &offset, "^=")) {
		op = LSH_ARITHM_ASSIGN_CIRC;
	} else if (peek_assign_op(parser, &offset, "|=")) {
		op = LSH_ARITHM_ASSIGN_OR;
	} else {
		return NULL;
	}
	

	char *name = malloc(name_len + 1);
	parser_read(parser, name, name_len);
	name[name_len] = '\0';

	parser_read(parser, NULL, offset - name_len); 

	struct lsh_arithm_expr *value = arithm_expr(parser);
	if (value == NULL) {
		free(name);
		parser_set_error(parser, "expected an assignment value");
		return NULL;
	}

	struct lsh_arithm_assign *a = lsh_arithm_assign_create(op, name, value);
	return &a->expr;
}

static struct lsh_arithm_expr *arithm_expr(struct lsh_parser *parser) {
	struct lsh_arithm_expr *expr = assignment(parser);
	if (expr != NULL) {
		return expr;
	}

	return ternary(parser);
}

struct lsh_arithm_expr *lsh_parse_arithm_expr(struct lsh_parser *parser) {
	consume_whitespace(parser);

	struct lsh_arithm_expr *expr = arithm_expr(parser);
	if (expr == NULL) {
		return NULL;
	}

	if (parser_peek_char(parser) != '\0') {
		parser_set_error(parser,
			"garbage at the end of the arithmetic expression");
		lsh_arithm_expr_destroy(expr);
		return NULL;
	}

	return expr;
}
