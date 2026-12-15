/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once

#define APP_DATA_DIR "/data/ps4webapp"

void log_open(void);
void log_line(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
