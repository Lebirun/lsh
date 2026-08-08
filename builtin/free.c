#include <errno.h>
#include <fcntl.h>
#include <lsh/shell.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "builtin.h"

#define UNIT_KB 0
#define UNIT_MB 1
#define UNIT_GB 2
#define UNIT_HUMAN 3

static unsigned int parse_mem_line(char *line, const char *name) {
	const char *p;
	unsigned int value;
	size_t len;

	len = strlen(name);
	if (strncmp(line, name, len) != 0) {
		return 0;
	}
	p = line + len;
	while (*p == ' ' || *p == '\t') {
		p++;
	}
	value = 0;
	while (*p >= '0' && *p <= '9') {
		value = value * 10 + (unsigned int)(*p - '0');
		p++;
	}
	return value;
}

static void print_mb_line(unsigned int mem_total, unsigned int mem_used,
		unsigned int mem_all_used, unsigned int mem_free) {
	unsigned int t_i;
	unsigned int t_d;
	unsigned int u_i;
	unsigned int u_d;
	unsigned int a_i;
	unsigned int a_d;
	unsigned int f_i;
	unsigned int f_d;

	t_i = mem_total / 1024;
	t_d = (mem_total % 1024) * 100 / 1024;
	u_i = mem_used / 1024;
	u_d = (mem_used % 1024) * 100 / 1024;
	a_i = mem_all_used / 1024;
	a_d = (mem_all_used % 1024) * 100 / 1024;
	f_i = mem_free / 1024;
	f_d = (mem_free % 1024) * 100 / 1024;
	printf("Mem:      %6u.%02u MB %6u.%02u MB %6u.%02u MB %6u.%02u MB\n",
		t_i, t_d, u_i, u_d, a_i, a_d, f_i, f_d);
}

static void print_gb_line(unsigned int mem_total, unsigned int mem_used,
		unsigned int mem_all_used, unsigned int mem_free) {
	unsigned int t_i;
	unsigned int t_d;
	unsigned int u_i;
	unsigned int u_d;
	unsigned int a_i;
	unsigned int a_d;
	unsigned int f_i;
	unsigned int f_d;

	t_i = mem_total / 1048576;
	t_d = (mem_total % 1048576) * 100 / 1048576;
	u_i = mem_used / 1048576;
	u_d = (mem_used % 1048576) * 100 / 1048576;
	a_i = mem_all_used / 1048576;
	a_d = (mem_all_used % 1048576) * 100 / 1048576;
	f_i = mem_free / 1048576;
	f_d = (mem_free % 1048576) * 100 / 1048576;
	printf("Mem:       %5u.%02u GB  %5u.%02u GB  %5u.%02u GB  %5u.%02u GB\n",
		t_i, t_d, u_i, u_d, a_i, a_d, f_i, f_d);
}

int __attribute__((section(".text.hot.user"))) builtin_free(
		struct mrsh_state *state, int argc, char *argv[]) {
	int unit_mode;
	int show_help;
	int i;
	int fd;
	int n;
	const char *p;
	char buf[512];
	char *line;
	unsigned int mem_total;
	unsigned int mem_free;
	unsigned int mem_used;
	unsigned int mem_all_used;

	(void)state;
	unit_mode = UNIT_KB;
	show_help = 0;
	mem_total = 0;
	mem_free = 0;
	mem_used = 0;
	mem_all_used = 0;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--help") == 0) {
			show_help = 1;
		}
		if (argv[i][0] == '-') {
			for (p = argv[i] + 1; *p; p++) {
				if (*p == 'h') {
					unit_mode = UNIT_HUMAN;
				} else if (*p == 'M') {
					unit_mode = UNIT_MB;
				} else if (*p == 'G') {
					unit_mode = UNIT_GB;
				} else if (*p == '?') {
					show_help = 1;
				}
			}
		}
	}

	if (show_help) {
		printf("Usage: free [OPTION]\n");
		printf("Display memory usage statistics.\n\n");
		printf("  -h         show sizes in human readable format\n");
		printf("  -M         show sizes in MB\n");
		printf("  -G         show sizes in GB\n");
		printf("  --help     display this help\n");
		return 0;
	}

	fd = open("/proc/meminfo", O_RDONLY);
	if (fd < 0) {
		fprintf(stderr, "free: cannot open /proc/meminfo: %s\n", strerror(errno));
		return 1;
	}

	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n < 0) {
		fprintf(stderr, "free: cannot read /proc/meminfo: %s\n", strerror(errno));
		return 1;
	}
	buf[n] = '\0';

	line = buf;
	while (*line) {
		if (strncmp(line, "MemTotal:", 9) == 0) {
			mem_total = parse_mem_line(line, "MemTotal:");
		} else if (strncmp(line, "MemFree:", 8) == 0) {
			mem_free = parse_mem_line(line, "MemFree:");
		} else if (strncmp(line, "MemUsed:", 8) == 0) {
			mem_used = parse_mem_line(line, "MemUsed:");
		} else if (strncmp(line, "MemAllUsed:", 11) == 0) {
			mem_all_used = parse_mem_line(line, "MemAllUsed:");
		}
		while (*line && *line != '\n') {
			line++;
		}
		if (*line == '\n') {
			line++;
		}
	}

	if (mem_used == 0 && mem_all_used == 0) {
		mem_all_used = mem_total - mem_free;
		mem_used = mem_all_used;
	}

	printf("                 total         used     all used         free\n");
	if (unit_mode == UNIT_MB) {
		print_mb_line(mem_total, mem_used, mem_all_used, mem_free);
	} else if (unit_mode == UNIT_GB) {
		print_gb_line(mem_total, mem_used, mem_all_used, mem_free);
	} else if (unit_mode == UNIT_HUMAN && mem_total >= 1048576) {
		print_gb_line(mem_total, mem_used, mem_all_used, mem_free);
	} else if (unit_mode == UNIT_HUMAN) {
		print_mb_line(mem_total, mem_used, mem_all_used, mem_free);
	} else {
		printf("Mem:       %8u KB  %8u KB  %8u KB  %8u KB\n",
			mem_total, mem_used, mem_all_used, mem_free);
	}

	return 0;
}
