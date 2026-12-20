/* the two symbols the reference util.h expects from cipherbench.c */
#include <stdio.h>
#include <stdlib.h>
#include "util.h"
struct cipherbench_params g_params;
__cold __noreturn void assertion_failed(const char *expr, const char *file, int line)
{ fprintf(stderr, "ASSERTION FAILED: %s (%s:%d)\n", expr, file, line); abort(); }
