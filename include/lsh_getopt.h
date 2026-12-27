#ifndef LSH_GETOPT_H
#define LSH_GETOPT_H

extern char *_lsh_optarg;
extern int _lsh_opterr, _lsh_optind, _lsh_optopt;

int _lsh_getopt(int argc, char * const argv[], const char *optstring);

#endif
