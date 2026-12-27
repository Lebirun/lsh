#ifndef LSH_PUBLIC_PARSER_H
#define LSH_PUBLIC_PARSER_H

#include <lsh/ast.h>
#include <stdio.h>

struct lsh_parser;
struct lsh_buffer;


typedef const char *(*lsh_parser_alias_func)(const char *name,
	void *user_data);


struct lsh_parser *lsh_parser_with_fd(int fd);

struct lsh_parser *lsh_parser_with_data(const char *buf, size_t len);

struct lsh_parser *lsh_parser_with_buffer(struct lsh_buffer *buf);
void lsh_parser_destroy(struct lsh_parser *parser);

struct lsh_program *lsh_parse_program(struct lsh_parser *parser);

struct lsh_program *lsh_parse_line(struct lsh_parser *parser);


struct lsh_arithm_expr *lsh_parse_arithm_expr(struct lsh_parser *parser);

bool lsh_parser_eof(struct lsh_parser *parser);

void lsh_parser_set_alias_func(struct lsh_parser *parser,
	lsh_parser_alias_func alias, void *user_data);

const char *lsh_parser_error(struct lsh_parser *parser,
	struct lsh_position *pos);

bool lsh_parser_continuation_line(struct lsh_parser *parser);

void lsh_parser_reset(struct lsh_parser *parser);

#endif
