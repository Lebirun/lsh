#ifndef FRONTEND_H
#define FRONTEND_H

#include <stddef.h>
#include <stdio.h>
#include <lsh/buffer.h>

void interactive_init(struct lsh_state *state);
size_t interactive_next(struct lsh_state *state,
		struct lsh_buffer *buffer, const char *prompt);

#endif
