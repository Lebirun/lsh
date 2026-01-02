#ifndef MRSH_PARSER_H
#define MRSH_PARSER_H

#include <lsh/ast.h>
#include <stdio.h>

struct mrsh_parser;
struct mrsh_buffer;


typedef const char *(*mrsh_parser_alias_func)(const char *name,
	void *user_data);


struct mrsh_parser *mrsh_parser_with_fd(int fd);

struct mrsh_parser *mrsh_parser_with_data(const char *buf, size_t len);

struct mrsh_parser *mrsh_parser_with_buffer(struct mrsh_buffer *buf);
void mrsh_parser_destroy(struct mrsh_parser *parser);

struct mrsh_program *mrsh_parse_program(struct mrsh_parser *parser);

struct mrsh_program *mrsh_parse_line(struct mrsh_parser *parser);


struct mrsh_arithm_expr *mrsh_parse_arithm_expr(struct mrsh_parser *parser);

bool mrsh_parser_eof(struct mrsh_parser *parser);

void mrsh_parser_set_alias_func(struct mrsh_parser *parser,
	mrsh_parser_alias_func alias, void *user_data);

const char *mrsh_parser_error(struct mrsh_parser *parser,
	struct mrsh_position *pos);

bool mrsh_parser_continuation_line(struct mrsh_parser *parser);

void mrsh_parser_reset(struct mrsh_parser *parser);

#endif
