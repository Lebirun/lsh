#ifndef SHELL_WORD_H
#define SHELL_WORD_H

#include <lsh/shell.h>


void expand_tilde(struct mrsh_state *state, struct mrsh_word **word_ptr,
	bool assignment);

void split_fields(struct mrsh_array *fields, const struct mrsh_word *word,
	const char *ifs);
void get_fields_str(struct mrsh_array *strs, const struct mrsh_array *fields);

char *word_to_pattern(const struct mrsh_word *word);

bool expand_pathnames(struct mrsh_array *expanded,
	const struct mrsh_array *fields);


#endif
