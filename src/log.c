/* SPDX-License-Identifier: GPL-3.0-only
 * Plain text log at /data/ps4webapp/app.log, rewritten on every start and
 * flushed per line so a crash still leaves the last step on disk. */
#include "log.h"
#include "version.h"
#include <stdarg.h>
#include <stdio.h>
#include <sys/stat.h>
#include <time.h>

static FILE *log_file;

void log_open(void)
{
    mkdir(APP_DATA_DIR, 0777);
    log_file = fopen(APP_DATA_DIR "/app.log", "w");
    log_line("PS4 WebApp %s started", APP_VERSION);
}

void log_line(const char *fmt, ...)
{
    if (!log_file) return;
    va_list ap;
    va_start(ap, fmt);
    fprintf(log_file, "%ld ", (long)time(NULL));
    vfprintf(log_file, fmt, ap);
    fputc('\n', log_file);
    va_end(ap);
    fflush(log_file);
}
