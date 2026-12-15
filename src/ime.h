/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stddef.h>

/* Shows the system keyboard for a web address. Returns 1 when the user
 * entered text (ASCII, written to out), 0 when cancelled, <0 on error. */
int ime_ask_url(int user_id, const char *title, char *out, size_t size);
