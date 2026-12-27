#ifndef AST_H
#define AST_H

#include <lsh/ast.h>

void command_list_array_finish(struct lsh_array *cmds);
void case_item_destroy(struct lsh_case_item *item);

#endif
