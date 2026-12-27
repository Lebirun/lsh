#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <fnmatch.h>
#include <lsh/buffer.h>
#include <lsh/parser.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"
#include "shell/process.h"
#include "shell/task.h"
#include "shell/word.h"

#define READ_SIZE 1024

static bool buffer_read_from(struct lsh_buffer *buf, int fd) {
	char chunk[READ_SIZE];
	ssize_t n;

	for (;;) {
		n = read(fd, chunk, sizeof(chunk));
		if (n < 0) {
			if (errno == EINTR) {
				continue;
			}
			perror("read");
			return false;
		}
		if (n == 0) {
			break;
		}
		if (!lsh_buffer_append(buf, chunk, n)) {
			return false;
		}
	}

	while (buf->len > 0 && buf->data[buf->len - 1] == '\n') {
		buf->len--;
	}
	return lsh_buffer_append_char(buf, '\0');
}

static bool naive_word_streq(struct lsh_word *word, const char *str) {
	while (word->type == LSH_WORD_LIST) {
		struct lsh_word_list *wl = lsh_word_get_list(word);
		if (wl->children.len != 1) {
			return false;
		}
		word = wl->children.data[0];
	}
	if (word->type != LSH_WORD_STRING) {
		return false;
	}
	struct lsh_word_string *ws = lsh_word_get_string(word);
	return strcmp(ws->str, str) == 0;
}

static bool is_print_traps(struct lsh_program *program) {
	if (program->body.len != 1) {
		return false;
	}
	struct lsh_command_list *cl = program->body.data[0];
	if (cl->ampersand || cl->and_or_list->type != LSH_AND_OR_LIST_PIPELINE) {
		return false;
	}
	struct lsh_pipeline *pipeline =
		lsh_and_or_list_get_pipeline(cl->and_or_list);
	if (pipeline->bang || pipeline->commands.len != 1) {
		return false;
	}
	struct lsh_command *cmd = pipeline->commands.data[0];
	if (cmd->type != LSH_SIMPLE_COMMAND) {
		return false;
	}
	struct lsh_simple_command *sc = lsh_command_get_simple_command(cmd);
	if (sc->name == NULL || !naive_word_streq(sc->name, "trap")) {
		return false;
	}
	if (sc->arguments.len == 1) {
		struct lsh_word *arg = sc->arguments.data[0];
		return naive_word_streq(arg, "--");
	} else {
		return sc->arguments.len == 0;
	}
}

static void swap_words(struct lsh_word **word_ptr, struct lsh_word *new_word) {
	lsh_word_destroy(*word_ptr);
	*word_ptr = new_word;
}

static int run_word_command(struct lsh_context *ctx, struct lsh_word **word_ptr) {
	struct lsh_word_command *wc = lsh_word_get_command(*word_ptr);
	struct lsh_process *process;
	struct lsh_buffer buf;
	struct lsh_word_string *ws;
	pid_t pid;
	int fds[2];
	int child_fd;
	int ret;

	if (pipe(fds) != 0) {
		perror("pipe");
		return TASK_STATUS_ERROR;
	}

	pid = fork();
	if (pid < 0) {
		perror("fork");
		close(fds[0]);
		close(fds[1]);
		return TASK_STATUS_ERROR;
	} else if (pid == 0) {
		close(fds[0]);

		if (fds[1] != STDOUT_FILENO) {
			dup2(fds[1], STDOUT_FILENO);
			close(fds[1]);
		}

		init_job_child_process(ctx->state);

		
		
		
		
		if (!wc->program || !is_print_traps(wc->program)) {
			reset_caught_traps(ctx->state);
		}

		if (wc->program != NULL) {
			lsh_run_program(ctx->state, wc->program);
		}

		exit(ctx->state->exit >= 0 ? ctx->state->exit : 0);
	}

	process = process_create(ctx->state, pid);

	close(fds[1]);
	child_fd = fds[0];

	memset(&buf, 0, sizeof(buf));
	if (!buffer_read_from(&buf, child_fd)) {
		lsh_buffer_finish(&buf);
		close(child_fd);
		ret = job_wait_process(process);
		process_destroy(process);
		return ret < 0 ? ret : TASK_STATUS_ERROR;
	}
	close(child_fd);

	ws = lsh_word_string_create(lsh_buffer_steal(&buf), false);
	ws->split_fields = true;
	swap_words(word_ptr, &ws->word);
	ret = job_wait_process(process);
	process_destroy(process);
	return ret;
}

static const char *parameter_get_value(struct lsh_state *state,
		const char *name) {
	struct lsh_state_priv *priv = state_get_priv(state);

	static char value[16];
	char *end;
	long lvalue = strtol(name, &end, 10);
	
	if (strcmp(name, "@") == 0 || strcmp(name, "*") == 0) {
		
		
		return NULL;
	} else if (strcmp(name, "#") == 0) {
		sprintf(value, "%d", state->frame->argc - 1);
		return value;
	} else if (strcmp(name, "?") == 0) {
		sprintf(value, "%d", state->last_status);
		return value;
	} else if (strcmp(name, "-") == 0) {
		return state_get_options(state);
	} else if (strcmp(name, "$") == 0) {
		sprintf(value, "%d", (int)getpid());
		return value;
	} else if (strcmp(name, "!") == 0) {
		for (ssize_t i = priv->jobs.len - 1; i >= 0; i--) {
			struct lsh_job *job = priv->jobs.data[i];
			if (job->processes.len == 0) {
				continue;
			}
			struct lsh_process *process =
				job->processes.data[job->processes.len - 1];
			sprintf(value, "%d", process->pid);
			return value;
		}
		
		return "";
	} else if (end[0] == '\0' && end != name) {
		if (lvalue >= state->frame->argc) {
			return NULL;
		}
		return state->frame->argv[lvalue];
	}
	
	return lsh_env_get(state, name, NULL);
}

static struct lsh_word *expand_positional_params(struct lsh_state *state,
		bool quote_args) {
	const char *ifs = lsh_env_get(state, "IFS", NULL);
	char sep[2] = {0};
	if (ifs == NULL) {
		sep[0] = ' ';
	} else {
		sep[0] = ifs[0];
	}

	struct lsh_array words = {0};
	for (int i = 1; i < state->frame->argc; i++) {
		const char *arg = state->frame->argv[i];
		if (i > 1 && sep[0] != '\0') {
			struct lsh_word_string *ws =
				lsh_word_string_create(strdup(sep), false);
			ws->split_fields = true;
			lsh_array_add(&words, &ws->word);
		}
		struct lsh_word_string *ws =
			lsh_word_string_create(strdup(arg), quote_args);
		ws->split_fields = true;
		lsh_array_add(&words, &ws->word);
	}

	struct lsh_word_list *wl = lsh_word_list_create(&words, false);
	return &wl->word;
}

static void mark_word_split_fields(struct lsh_word *word) {
	switch (word->type) {
	case LSH_WORD_STRING:;
		struct lsh_word_string *ws = lsh_word_get_string(word);
		ws->split_fields = true;
		break;
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);
		for (size_t i = 0; i < wl->children.len; i++) {
			mark_word_split_fields(wl->children.data[i]);
		}
		break;
	default:
		break;
	}
}

static struct lsh_word *create_word_string(const char *str) {
	struct lsh_word_string *ws = lsh_word_string_create(strdup(str), false);
	return &ws->word;
}

static struct lsh_word *copy_word_or_null(struct lsh_word *word) {
	if (word != NULL) {
		return lsh_word_copy(word);
	} else {
		return create_word_string("");
	}
}

static bool is_null_word(const struct lsh_word *word) {
	switch (word->type) {
	case LSH_WORD_STRING:;
		const struct lsh_word_string *ws = lsh_word_get_string(word);
		return ws->str[0] == '\0';
	case LSH_WORD_LIST:;
		const struct lsh_word_list *wl = lsh_word_get_list(word);
		for (size_t i = 0; i < wl->children.len; i++) {
			const struct lsh_word *child = wl->children.data[i];
			if (!is_null_word(child)) {
				return false;
			}
		}
		return true;
	default:
		abort();
	}
}

static int apply_parameter_cond_op(struct lsh_context *ctx,
		struct lsh_word_parameter *wp, struct lsh_word *value,
		struct lsh_word **result) {
	switch (wp->op) {
	case LSH_PARAM_NONE:
		*result = value;
		return 0;
	case LSH_PARAM_MINUS:
		if (value == NULL || (wp->colon && is_null_word(value))) {
			lsh_word_destroy(value);
			*result = copy_word_or_null(wp->arg);
		} else {
			*result = value;
		}
		return 0;
	case LSH_PARAM_EQUAL:
		if (value == NULL || (wp->colon && is_null_word(value))) {
			lsh_word_destroy(value);
			*result = copy_word_or_null(wp->arg);
			int ret = run_word(ctx, result);
			if (ret < 0) {
				return ret;
			}
			char *str = lsh_word_str(*result);
			lsh_env_set(ctx->state, wp->name, str, 0);
			free(str);
		} else {
			*result = value;
		}
		return 0;
	case LSH_PARAM_QMARK:
		if (value == NULL || (wp->colon && is_null_word(value))) {
			lsh_word_destroy(value);
			char *err_msg;
			if (wp->arg != NULL) {
				struct lsh_word *err_msg_word = lsh_word_copy(wp->arg);
				int ret = run_word(ctx, &err_msg_word);
				if (ret < 0) {
					return ret;
				}
				err_msg = lsh_word_str(err_msg_word);
				lsh_word_destroy(err_msg_word);
			} else {
				err_msg = strdup("parameter not set or null");
			}
			fprintf(stderr, "%s: %s: %s\n", ctx->state->frame->argv[0],
				wp->name, err_msg);
			free(err_msg);
			
			return TASK_STATUS_ERROR;
		} else {
			*result = value;
		}
		return 0;
	case LSH_PARAM_PLUS:
		if (value == NULL || (wp->colon && is_null_word(value))) {
			*result = create_word_string("");
		} else {
			*result = copy_word_or_null(wp->arg);
		}
		lsh_word_destroy(value);
		return 0;
	default:
		abort(); 
	}
}

static char *trim_str(const char *str, const char *cut, bool suffix) {
	size_t len = strlen(str);
	size_t cut_len = strlen(cut);
	if (cut_len <= len) {
		if (!suffix && memcmp(str, cut, cut_len) == 0) {
			return strdup(str + cut_len);
		}
		if (suffix && memcmp(str + len - cut_len, cut, cut_len) == 0) {
			return strndup(str, len - cut_len);
		}
	}
	return strdup(str);
}

static char *trim_pattern(const char *str, const char *pattern, bool suffix,
		bool largest) {
	size_t len = strlen(str);
	ssize_t begin, end, delta;
	if ((!suffix && !largest) || (suffix && largest)) {
		begin = 0;
		end = len;
		delta = 1;
	} else {
		begin = len - 1;
		end = -1;
		delta = -1;
	}

	char *buf = strdup(str);
	for (ssize_t i = begin; i != end; i += delta) {
		char ch = buf[i];
		buf[i] = '\0';

		const char *match, *trimmed;
		if (!suffix) {
			match = buf;
			trimmed = str + i;
		} else {
			match = str + i;
			trimmed = buf;
		}

		if (fnmatch(pattern, match, 0) == 0) {
			char *result = strdup(trimmed);
			free(buf);
			return result;
		}

		buf[i] = ch;
	}
	free(buf);

	return strdup(str);
}

static int apply_parameter_str_op(struct lsh_context *ctx,
		struct lsh_word_parameter *wp, const char *str,
		struct lsh_word **result) {
	switch (wp->op) {
	case LSH_PARAM_LEADING_HASH:
		if (str == NULL && (ctx->state->options & LSH_OPT_NOUNSET)) {
			*result = NULL;
			return 0;
		}

		int len = 0;
		if (str != NULL) {
			len = strlen(str);
		}
		char len_str[32];
		snprintf(len_str, sizeof(len_str), "%d", len);
		*result = create_word_string(len_str);
		return 0;
	case LSH_PARAM_PERCENT:
	case LSH_PARAM_DPERCENT:
	case LSH_PARAM_HASH:
	case LSH_PARAM_DHASH:
		if (str == NULL) {
			*result = NULL;
			return 0;
		} else if (wp->arg == NULL) {
			*result = create_word_string(str);
			return 0;
		}

		bool suffix = wp->op == LSH_PARAM_PERCENT ||
			wp->op == LSH_PARAM_DPERCENT;
		bool largest = wp->op == LSH_PARAM_DPERCENT ||
			wp->op == LSH_PARAM_DHASH;

		struct lsh_word *pattern = lsh_word_copy(wp->arg);
		int ret = run_word(ctx, &pattern);
		if (ret < 0) {
			return ret;
		}

		char *result_str;
		char *pattern_str = word_to_pattern(pattern);
		if (pattern_str == NULL) {
			char *arg = lsh_word_str(pattern);
			lsh_word_destroy(pattern);
			result_str = trim_str(str, arg, suffix);
			free(arg);
		} else {
			lsh_word_destroy(pattern);
			result_str = trim_pattern(str, pattern_str, suffix, largest);
			free(pattern_str);
		}

		struct lsh_word_string *result_ws =
			lsh_word_string_create(result_str, false);
		*result = &result_ws->word;
		return 0;
	default:
		abort();
	}
}

static int run_word_arithmetic(struct lsh_context *ctx,
		struct lsh_word **word_ptr) {
	struct lsh_word_arithmetic *wa = lsh_word_get_arithmetic(*word_ptr);
	struct lsh_word_string *ws;
	struct lsh_buffer input;
	struct lsh_parser *parser;
	struct lsh_arithm_expr *expr;
	struct lsh_position err_pos;
	const char *err_msg;
	char buf[32];
	long result;
	int ret;

	ret = run_word(ctx, &wa->body);
	if (ret < 0) {
		return ret;
	}

	input.data = lsh_word_str(wa->body);
	if (input.data == NULL) {
		return TASK_STATUS_ERROR;
	}
	input.len = strlen(input.data);
	input.cap = input.len + 1;
	parser = lsh_parser_with_buffer(&input);
	if (parser == NULL) {
		lsh_buffer_finish(&input);
		return TASK_STATUS_ERROR;
	}

	expr = lsh_parse_arithm_expr(parser);
	ret = TASK_STATUS_ERROR;
	if (expr == NULL) {
		err_msg = lsh_parser_error(parser, &err_pos);
		if (err_msg != NULL) {
			fprintf(stderr, "%s (arithmetic %d:%d): %s\n",
				ctx->state->frame->argv[0], err_pos.line, err_pos.column,
				err_msg);
		} else {
			fprintf(stderr, "expected an arithmetic expression\n");
		}
	} else if (lsh_run_arithm_expr(ctx->state, expr, &result)) {
		snprintf(buf, sizeof(buf), "%ld", result);
		ws = lsh_word_string_create(strdup(buf), false);
		ws->split_fields = true;
		swap_words(word_ptr, &ws->word);
		ret = 0;
	}
	lsh_arithm_expr_destroy(expr);
	lsh_parser_destroy(parser);
	lsh_buffer_finish(&input);
	return ret;
}

static int _run_word(struct lsh_context *ctx, struct lsh_word **word_ptr,
		bool double_quoted) {
	struct lsh_word *word = *word_ptr;

	int ret;
	switch (word->type) {
	case LSH_WORD_STRING:;
		return 0;
	case LSH_WORD_PARAMETER:;
		struct lsh_word_parameter *wp = lsh_word_get_parameter(word);

		const char *value = parameter_get_value(ctx->state, wp->name);
		char lineno[16];
		if (value == NULL && strcmp(wp->name, "LINENO") == 0) {
			struct lsh_position pos;
			lsh_word_range(word, &pos, NULL);

			snprintf(lineno, sizeof(lineno), "%d", pos.line);

			value = lineno;
		}

		struct lsh_word *result = NULL;
		switch (wp->op) {
		case LSH_PARAM_NONE:
		case LSH_PARAM_MINUS:
		case LSH_PARAM_EQUAL:
		case LSH_PARAM_QMARK:
		case LSH_PARAM_PLUS:;
			struct lsh_word *value_word;
			if (strcmp(wp->name, "@") == 0) {
				
				
				value_word = expand_positional_params(ctx->state,
					double_quoted);
			} else if (strcmp(wp->name, "*") == 0) {
				value_word = expand_positional_params(ctx->state, false);
			} else if (value != NULL) {
				value_word = create_word_string(value);
			} else {
				value_word = NULL;
			}

			ret = apply_parameter_cond_op(ctx, wp, value_word, &result);
			if (ret < 0) {
				return ret;
			}
			break;
		case LSH_PARAM_LEADING_HASH:
		case LSH_PARAM_PERCENT:
		case LSH_PARAM_DPERCENT:
		case LSH_PARAM_HASH:
		case LSH_PARAM_DHASH:
			if (strcmp(wp->name, "@") == 0 || strcmp(wp->name, "*") == 0 ||
					(wp->op != LSH_PARAM_LEADING_HASH &&
					strcmp(wp->name, "#") == 0)) {
				fprintf(stderr, "%s: using this parameter operator on $%s "
					"is undefined behaviour\n",
					ctx->state->frame->argv[0], wp->name);
				return TASK_STATUS_ERROR;
			}

			ret = apply_parameter_str_op(ctx, wp, value, &result);
			if (ret < 0) {
				return ret;
			}
			break;
		}

		if (result == NULL) {
			if ((ctx->state->options & LSH_OPT_NOUNSET)) {
				fprintf(stderr, "%s: %s: unbound variable\n",
						ctx->state->frame->argv[0], wp->name);
				return TASK_STATUS_ERROR;
			}
			result = create_word_string("");
		}
		mark_word_split_fields(result);
		if (result->type != LSH_WORD_STRING) {
			ret = run_word(ctx, &result);
			if (ret < 0) {
				return ret;
			}
		}
		swap_words(word_ptr, result);
		return 0;
	case LSH_WORD_COMMAND:
		return run_word_command(ctx, word_ptr);
	case LSH_WORD_ARITHMETIC:
		return run_word_arithmetic(ctx, word_ptr);
	case LSH_WORD_LIST:;
		struct lsh_word_list *wl = lsh_word_get_list(word);

		struct lsh_array at_sign_words = {0};
		for (size_t i = 0; i < wl->children.len; ++i) {
			struct lsh_word **child_ptr =
				(struct lsh_word **)&wl->children.data[i];

			bool is_at_sign = false;
			if ((*child_ptr)->type == LSH_WORD_PARAMETER) {
				struct lsh_word_parameter *wp =
					lsh_word_get_parameter(*child_ptr);
				is_at_sign = strcmp(wp->name, "@") == 0;
			}

			ret = _run_word(ctx, child_ptr,
				double_quoted || wl->double_quoted);
			if (ret < 0) {
				return ret;
			}

			if (wl->double_quoted && is_at_sign) {
				
				
				lsh_array_add(&at_sign_words, *child_ptr);
			}
		}

		if (at_sign_words.len > 0) {
			
			
			struct lsh_array quoted = {0};
			struct lsh_array unquoted = {0};
			size_t at_sign_idx = 0;
			for (size_t i = 0; i < wl->children.len; i++) {
				struct lsh_word *child = wl->children.data[i];
				wl->children.data[i] = NULL; 
				if (at_sign_idx >= at_sign_words.len ||
						child != at_sign_words.data[at_sign_idx]) {
					lsh_array_add(&quoted, child);
					continue;
				}

				if (quoted.len > 0) {
					struct lsh_word_list *quoted_wl =
						lsh_word_list_create(&quoted, true);
					lsh_array_add(&unquoted, &quoted_wl->word);
					
					quoted = (struct lsh_array){0};
				}

				lsh_array_add(&unquoted, at_sign_words.data[at_sign_idx]);

				at_sign_idx++;
			}
			if (quoted.len > 0) {
				struct lsh_word_list *quoted_wl =
					lsh_word_list_create(&quoted, true);
				lsh_array_add(&unquoted, &quoted_wl->word);
			}

			struct lsh_word_list *unquoted_wl =
				lsh_word_list_create(&unquoted, false);
			swap_words(word_ptr, &unquoted_wl->word);
		}
		lsh_array_finish(&at_sign_words);

		return 0;
	}
	abort();
}

int run_word(struct lsh_context *ctx, struct lsh_word **word_ptr) {
	return _run_word(ctx, word_ptr, false);
}

int expand_word(struct lsh_context *ctx, const struct lsh_word *src,
		struct lsh_array *expanded_fields) {
	struct lsh_word *word;
	const struct lsh_word_string *literal;
	struct lsh_array fields = {0};
	const char *ifs;
	char *str;
	bool noglob;
	int ret;
	size_t i;

	noglob = ctx->state->options & LSH_OPT_NOGLOB;
	if (src->type == LSH_WORD_STRING) {
		literal = lsh_word_get_string(src);
		if (!literal->split_fields && (literal->single_quoted ||
				(literal->str[0] != '~' &&
				(noglob || !strpbrk(literal->str, "*?[]"))))) {
			str = strdup(literal->str);
			if (str == NULL || lsh_array_add(expanded_fields, str) < 0) {
				free(str);
				return TASK_STATUS_ERROR;
			}
			return 0;
		}
	}

	word = lsh_word_copy(src);
	expand_tilde(ctx->state, &word, false);

	ret = run_word(ctx, &word);
	if (ret < 0) {
		lsh_word_destroy(word);
		return ret;
	}

	ifs = lsh_env_get(ctx->state, "IFS", NULL);
	split_fields(&fields, word, ifs);
	lsh_word_destroy(word);

	if (ctx->state->options & LSH_OPT_NOGLOB) {
		get_fields_str(expanded_fields, &fields);
	} else if (!expand_pathnames(expanded_fields, &fields)) {
		ret = TASK_STATUS_ERROR;
	}

	for (i = 0; i < fields.len; ++i) {
		lsh_word_destroy(fields.data[i]);
	}
	lsh_array_finish(&fields);

	return ret;
}
