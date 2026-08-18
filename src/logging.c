#include "local_llm_operator.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static FILE *g_log_file = NULL;

void logging_init(const char *log_file) {
    if (log_file == NULL || log_file[0] == '\0') {
        g_log_file = stdout;
        return;
    }

    g_log_file = fopen(log_file, "a");
    if (g_log_file == NULL) {
        g_log_file = stdout;
    }
}

void logging_log(const char *component, const char *level, const char *message) {
    time_t now = time(NULL);
    char timebuf[64];
    struct tm *ltm = localtime(&now);

    if (ltm == NULL) {
        return;
    }

    strftime(timebuf, sizeof(timebuf), "%Y-%m-%dT%H:%M:%SZ", ltm);

    if (g_log_file == NULL) {
        g_log_file = stdout;
    }

    fprintf(g_log_file, "[%s] [%s] [%s] %s\n", timebuf, level, component != NULL ? component : "operator", message != NULL ? message : "");
    fflush(g_log_file);
}
