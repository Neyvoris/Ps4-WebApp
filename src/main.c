/* SPDX-License-Identifier: GPL-3.0-only
 * PS4 WebApp: a controller-driven home screen of websites. Each tile opens its
 * site in the PS4's own web engine as a full-screen view without browser
 * chrome, so a site feels like an app. The launcher closes its own display
 * while a site is open so the web engine gets the memory and GPU time. */
#include <stddef.h>
#include <stdint.h>
#include "ime.h"
#include "log.h"
#include "pad.h"
#include "screen.h"
#include "sites.h"
#include "version.h"
#include "web.h"
#include <orbis/CommonDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>
#include <orbis/libkernel.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum {
    COLS = 4, ROWS = 3, TILE_W = 266, TILE_H = 150, GAP = 24,
    GRID_X = (UI_WIDTH - (COLS * TILE_W + (COLS - 1) * GAP)) / 2, GRID_Y = 130
};

static const uint32_t BG = RGB(14, 16, 22), BAR = RGB(24, 28, 38), WHITE = RGB(240, 242, 246),
                      DIM = RGB(140, 148, 166), ACCENT = RGB(64, 156, 255), WARN = RGB(255, 170, 60);

static SiteList sites;
static int selected, first_row, user_id = -1;
static char toast[160];
static uint64_t toast_until;
static enum { CONFIRM_NONE, CONFIRM_REMOVE, CONFIRM_EXIT } confirm;

static uint64_t now_us(void) { return sceKernelGetProcessTime(); }

static void show_toast(const char *text)
{
    snprintf(toast, sizeof toast, "%s", text);
    toast_until = now_us() + 3000000;
}

static uint32_t tile_color(const char *name)
{
    static const uint32_t palette[] = {
        RGB(48, 63, 159), RGB(0, 105, 92), RGB(123, 31, 162), RGB(191, 54, 12),
        RGB(21, 101, 192), RGB(46, 125, 50), RGB(173, 20, 87), RGB(69, 90, 100)
    };
    unsigned h = 5381;
    for (const char *p = name; *p; ++p) h = h * 33 + (unsigned char)*p;
    return palette[h % (sizeof palette / sizeof *palette)];
}

static void draw_tile(int index, int x, int y)
{
    bool is_add = index == sites.count;
    bool sel = index == selected;
    uint32_t color = is_add ? RGB(36, 42, 56) : tile_color(sites.items[index].name);
    draw_rect(x, y, TILE_W, TILE_H, color);
    if (sel) draw_frame(x - 6, y - 6, TILE_W + 12, TILE_H + 12, 4, WHITE);
    if (is_add) {
        draw_text(x + (TILE_W - text_width(6, "+")) / 2, y + 30, 6, WHITE, "+", 0);
        draw_text(x + (TILE_W - text_width(2, "Add site")) / 2, y + 100, 2, DIM, "Add site", 0);
        return;
    }
    const Site *s = &sites.items[index];
    int scale = text_width(3, s->name) <= TILE_W - 32 ? 3 : 2;
    draw_text(x + 16, y + 20, scale, WHITE, s->name, TILE_W - 32);
    char host[64];
    site_host(s, host, sizeof host);
    draw_text(x + 16, y + TILE_H - 26, 1, RGB(220, 224, 232), host, TILE_W - 32);
    if (s->browser_bar) draw_text(x + TILE_W - 16 - text_width(1, "BAR"), y + 12, 1, WARN, "BAR", 0);
}

static void draw_ui(void)
{
    if (!screen_begin()) return;
    draw_clear(BG);
    draw_text(GRID_X, 44, 4, WHITE, "PS4 WebApp", 0);
    draw_text(UI_WIDTH - GRID_X - text_width(1, "v" APP_VERSION), 60, 1, DIM, "v" APP_VERSION, 0);

    int total = sites.count + 1;
    for (int i = first_row * COLS; i < total && i < (first_row + ROWS) * COLS; ++i) {
        int col = i % COLS, row = i / COLS - first_row;
        draw_tile(i, GRID_X + col * (TILE_W + GAP), GRID_Y + row * (TILE_H + GAP));
    }
    if (first_row > 0) draw_text(UI_WIDTH / 2 - 8, GRID_Y - 30, 2, DIM, "^", 0);
    if ((first_row + ROWS) * COLS < total) draw_text(UI_WIDTH / 2 - 8, 636, 2, DIM, "v", 0);

    draw_rect(0, 664, UI_WIDTH, 56, BAR);
    const char *hint;
    uint32_t hint_color = DIM;
    if (confirm == CONFIRM_REMOVE) {
        hint = "Press OPTIONS again to remove this site, any other button to keep it";
        hint_color = WARN;
    } else if (confirm == CONFIRM_EXIT) {
        hint = "Press CIRCLE again to quit, any other button to stay";
        hint_color = WARN;
    } else if (selected == sites.count) {
        hint = "X: type an address    CIRCLE: quit";
    } else {
        hint = "X: open   SQUARE: PS4 Browser   TRIANGLE: bar on/off   L1/R1: move   OPTIONS: remove";
    }
    draw_text(GRID_X, 686, 1, hint_color, hint, UI_WIDTH - 2 * GRID_X);
    if (toast[0] && now_us() < toast_until) {
        int w = text_width(2, toast) + 40;
        draw_rect((UI_WIDTH - w) / 2, 590, w, 44, ACCENT);
        draw_text((UI_WIDTH - w) / 2 + 20, 604, 2, WHITE, toast, 0);
    }
    screen_present();
}

static void keep_visible(void)
{
    int row = selected / COLS;
    if (row < first_row) first_row = row;
    if (row >= first_row + ROWS) first_row = row - ROWS + 1;
}

static void open_site(int index)
{
    const Site *s = &sites.items[index];
    log_line("open %s (%s)", s->name, s->url);
    /* Give the web engine the display memory and GPU time while it runs. */
    screen_close();
    WebResult r = web_open(s->url, !s->browser_bar, user_id);
    screen_open();
    if (r == WEB_HANDED_TO_BROWSER) show_toast("Opened in the PS4 Browser");
    else if (r == WEB_FAILED) show_toast("Could not open this site (see app.log)");
}

static void add_site(void)
{
    char typed[URL_LEN];
    int rc = ime_ask_url(user_id, "Web address, e.g. youtube.com/tv", typed, sizeof typed);
    if (rc <= 0) {
        if (rc < 0) show_toast("The keyboard did not open");
        return;
    }
    int index = sites_add_url(&sites, typed);
    if (index < 0) {
        show_toast(sites.count >= MAX_SITES ? "The list is full" : "That address is not valid");
        return;
    }
    sites_save(&sites);
    selected = index;
    keep_visible();
    show_toast("Site added");
}

static bool handle_input(uint32_t pressed)
{
    if (!pressed) return true;
    int total = sites.count + 1;
    bool on_site = selected < sites.count;

    if (confirm != CONFIRM_NONE) {
        if (confirm == CONFIRM_REMOVE && (pressed & PAD_OPTIONS) && on_site) {
            sites_remove(&sites, selected);
            sites_save(&sites);
            if (selected > sites.count) selected = sites.count;
            show_toast("Site removed");
        } else if (confirm == CONFIRM_EXIT && (pressed & PAD_CIRCLE)) {
            return false;
        }
        confirm = CONFIRM_NONE;
        keep_visible();
        return true;
    }

    if ((pressed & PAD_LEFT) && selected > 0) --selected;
    if ((pressed & PAD_RIGHT) && selected + 1 < total) ++selected;
    if ((pressed & PAD_UP) && selected >= COLS) selected -= COLS;
    if (pressed & PAD_DOWN) selected = selected + COLS < total ? selected + COLS : total - 1;

    if (pressed & PAD_CROSS) {
        if (on_site) open_site(selected);
        else add_site();
    } else if (pressed & PAD_CIRCLE) {
        confirm = CONFIRM_EXIT;
    } else if (on_site && (pressed & PAD_SQUARE)) {
        if (web_open_in_browser_app(sites.items[selected].url) != 0)
            show_toast("The PS4 Browser did not start");
    } else if (on_site && (pressed & PAD_TRIANGLE)) {
        Site *s = &sites.items[selected];
        s->browser_bar = !s->browser_bar;
        sites_save(&sites);
        show_toast(s->browser_bar ? "Opens with the browser bar" : "Opens full screen");
    } else if (on_site && (pressed & PAD_L1) && selected > 0) {
        sites_swap(&sites, selected, selected - 1);
        --selected;
        sites_save(&sites);
    } else if (on_site && (pressed & PAD_R1) && selected + 1 < sites.count) {
        sites_swap(&sites, selected, selected + 1);
        ++selected;
        sites_save(&sites);
    } else if (on_site && (pressed & PAD_OPTIONS)) {
        confirm = CONFIRM_REMOVE;
    }
    keep_visible();
    return true;
}

int main(void)
{
    log_open();
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_USER_SERVICE);
    OrbisUserServiceInitializeParams params = {.priority = ORBIS_KERNEL_PRIO_FIFO_LOWEST};
    sceUserServiceInitialize(&params);
    sceUserServiceGetInitialUser(&user_id);
    log_line("user 0x%08x", (unsigned)user_id);
    sceCommonDialogInitialize();
    sites_load(&sites);

    if (screen_open() < 0) {
        log_line("no display, exiting");
        sceSystemServiceLoadExec("exit", NULL);
        return 1;
    }
    pad_open(user_id);
    sceSystemServiceHideSplashScreen();

    bool running = true;
    while (running) {
        running = handle_input(pad_pressed());
        draw_ui();
        usleep(16000);
    }
    log_line("exit");
    pad_close();
    screen_close();
    sceSystemServiceLoadExec("exit", NULL);
    return 0;
}
