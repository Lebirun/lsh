#ifndef SHELL_WORD_H
#define SHELL_WORD_H

#include <lsh/shell.h>


void expand_tilde(struct lsh_state *state, struct lsh_word **word_ptr,
	bool assignment);

void split_fields(struct lsh_array *fields, const struct lsh_word *word,
	const char *ifs);
void get_fields_str(struct lsh_array *strs, const struct lsh_array *fields);

char *word_to_pattern(const struct lsh_word *word);

bool expand_pathnames(struct lsh_array *expanded,
	const struct lsh_array *fields);


#endif
