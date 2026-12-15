/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdbool.h>

typedef enum {
    WEB_CLOSED,          /* the web view was shown and has been closed */
    WEB_HANDED_TO_BROWSER, /* the PS4 Browser app was started instead */
    WEB_FAILED
} WebResult;

/* Shows url in the system web view (libSceWebBrowserDialog). full_screen
 * hides the browser bar. Blocks until the user leaves the page. When the
 * web view won't open, falls back to the PS4 Browser app. */
WebResult web_open(const char *url, bool full_screen, int user_id);
/* Starts the PS4 Browser app on url (returns at once). */
int web_open_in_browser_app(const char *url);
