/* SPDX-License-Identifier: GPL-3.0-only
 * sites.txt holds one site per line:  Name|https://address|flags
 * flags is optional; "bar" opens the site with the PS4 browser's own bar.
 * Lines starting with # are comments. Edit it over FTP or add sites in the app. */
#include "log.h"
#include "sites.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static const char *const defaults[][2] = {
    {"YouTube TV", "https://www.youtube.com/tv"},
    {"Twitch", "https://www.twitch.tv"},
    {"Wikipedia", "https://en.m.wikipedia.org"},
    {"Reddit", "https://old.reddit.com"},
    {"Google", "https://www.google.com"},
    {"GitHub", "https://github.com"},
};

static void copy(char *dst, const char *src, size_t size)
{
    snprintf(dst, size, "%s", src);
}

static char *trim(char *s)
{
    while (isspace((unsigned char)*s)) ++s;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) *--end = 0;
    return s;
}

static bool safe_url(const char *url)
{
    if (strncmp(url, "https://", 8) && strncmp(url, "http://", 7)) return false;
    for (const char *p = url; *p; ++p)
        if ((unsigned char)*p < 0x21 || *p == '|') return false;
    return true;
}

static void load_defaults(SiteList *list)
{
    list->count = 0;
    for (size_t i = 0; i < sizeof defaults / sizeof *defaults && list->count < MAX_SITES; ++i) {
        Site *s = &list->items[list->count++];
        copy(s->name, defaults[i][0], sizeof s->name);
        copy(s->url, defaults[i][1], sizeof s->url);
        s->browser_bar = false;
    }
}

void sites_load(SiteList *list)
{
    memset(list, 0, sizeof *list);
    FILE *f = fopen(SITES_PATH, "r");
    if (!f) {
        load_defaults(list);
        sites_save(list);
        log_line("no sites.txt yet: wrote %d default sites", list->count);
        return;
    }
    char line[URL_LEN + NAME_LEN + 32];
    while (list->count < MAX_SITES && fgets(line, sizeof line, f)) {
        char *s = trim(line);
        if (!*s || *s == '#') continue;
        char *name = s, *url = strchr(s, '|');
        if (!url) continue;
        *url++ = 0;
        char *flags = strchr(url, '|');
        if (flags) *flags++ = 0;
        name = trim(name);
        url = trim(url);
        if (!*name || !safe_url(url) || strlen(url) >= URL_LEN) {
            log_line("sites.txt: skipped a line (bad name or address)");
            continue;
        }
        Site *site = &list->items[list->count++];
        copy(site->name, name, sizeof site->name);
        copy(site->url, url, sizeof site->url);
        site->browser_bar = flags && strstr(flags, "bar");
    }
    fclose(f);
    log_line("loaded %d sites", list->count);
}

bool sites_save(const SiteList *list)
{
    const char *tmp = SITES_PATH ".tmp";
    FILE *f = fopen(tmp, "w");
    if (!f) return false;
    fputs("# PS4 WebApp sites: Name|address|flags   (flags: bar = show the browser bar)\n", f);
    for (int i = 0; i < list->count; ++i) {
        const Site *s = &list->items[i];
        fprintf(f, "%s|%s%s\n", s->name, s->url, s->browser_bar ? "|bar" : "");
    }
    bool ok = fclose(f) == 0;
    if (ok) {
        remove(SITES_PATH);
        ok = rename(tmp, SITES_PATH) == 0;
    }
    if (!ok) log_line("could not save sites.txt");
    return ok;
}

void site_host(const Site *site, char *out, int size)
{
    const char *h = strstr(site->url, "://");
    h = h ? h + 3 : site->url;
    copy(out, h, (size_t)size);
    char *slash = strchr(out, '/');
    if (slash && slash[1] == 0) *slash = 0; /* drop a lone trailing slash */
}

int sites_add_url(SiteList *list, const char *typed)
{
    if (list->count >= MAX_SITES) return -1;
    char buf[URL_LEN];
    copy(buf, typed, sizeof buf);
    char *t = trim(buf);
    if (!*t) return -1;
    Site site;
    memset(&site, 0, sizeof site);
    if (strstr(t, "://")) copy(site.url, t, sizeof site.url);
    else snprintf(site.url, sizeof site.url, "https://%s", t);
    if (!safe_url(site.url)) return -1;

    char host[NAME_LEN];
    site_host(&site, host, sizeof host);
    char *end = strpbrk(host, "/:?#");
    if (end) *end = 0;
    const char *name = strncmp(host, "www.", 4) == 0 ? host + 4 : host;
    copy(site.name, name, sizeof site.name);
    char *dot = strrchr(site.name, '.');
    bool numeric = strspn(site.name, "0123456789.") == strlen(site.name);
    if (dot && dot != site.name && !numeric) *dot = 0; /* "youtube.com" -> "youtube", IPs stay whole */
    if (site.name[0]) site.name[0] = (char)toupper((unsigned char)site.name[0]);

    list->items[list->count] = site;
    return list->count++;
}

void sites_remove(SiteList *list, int index)
{
    if (index < 0 || index >= list->count) return;
    memmove(&list->items[index], &list->items[index + 1],
            (size_t)(list->count - index - 1) * sizeof(Site));
    --list->count;
}

void sites_swap(SiteList *list, int a, int b)
{
    if (a < 0 || b < 0 || a >= list->count || b >= list->count) return;
    Site t = list->items[a];
    list->items[a] = list->items[b];
    list->items[b] = t;
}
