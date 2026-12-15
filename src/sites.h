/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include "log.h"
#include <stdbool.h>

enum { MAX_SITES = 48, NAME_LEN = 32, URL_LEN = 512 };

typedef struct {
    char name[NAME_LEN];
    char url[URL_LEN];
    bool browser_bar; /* open with the PS4 browser's own bar instead of full screen */
} Site;

typedef struct {
    Site items[MAX_SITES];
    int count;
} SiteList;

#define SITES_PATH APP_DATA_DIR "/sites.txt"

/* Loads sites.txt, or writes the default list on first run. */
void sites_load(SiteList *list);
bool sites_save(const SiteList *list);
/* Adds a site from a typed address. Adds https:// when no scheme is given and
 * derives the name from the host. Returns its index or -1. */
int sites_add_url(SiteList *list, const char *typed);
void sites_remove(SiteList *list, int index);
void sites_swap(SiteList *list, int a, int b);
/* "www.youtube.com/tv" style host for the tile's second line. */
void site_host(const Site *site, char *out, int size);
