/* SPDX-License-Identifier: GPL-3.0-only
 * libSceWebBrowserDialog is the PS4's own WebKit (the same engine as the
 * Browser app), shown as a system dialog on top of this app. OpenOrbis only
 * ships untyped stubs; the 328-byte parameter layout below is the one used by
 * other homebrew that opens it (PS4Mount, RommPS, HearBridge). */
#include <stddef.h>
#include <stdint.h>
#include "web.h"
#include "log.h"
#include "pad.h"
#include <orbis/CommonDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    OrbisCommonDialogBaseParam base;
    uint64_t size;
    int32_t mode; /* 1: the dialog's own layout with a browser bar, 2: the rectangle below */
    int32_t user_id;
    const char *url;
    void *callback_init;
    uint16_t width, height, pos_x, pos_y;
    uint32_t parts;
    uint16_t header_width, header_x, header_y, pad0;
    uint32_t control;
    void *ime_param;
    void *webview_param;
    uint32_t animation;
    uint8_t reserved[202];
    uint16_t pad1;
} WebDialogParam;
_Static_assert(sizeof(WebDialogParam) == 328, "SceWebBrowserDialogParam is 328 bytes");
_Static_assert(offsetof(WebDialogParam, url) == 64, "url offset");
_Static_assert(offsetof(WebDialogParam, animation) == 120, "animation offset");

int sceWebBrowserDialogInitialize(void);
int sceWebBrowserDialogOpen(WebDialogParam *param);
int sceWebBrowserDialogUpdateStatus(void);
int sceWebBrowserDialogClose(void);
int sceWebBrowserDialogTerminate(void);
/* OpenOrbis declares this without parameters. */
int launch_web_browser(const char *uri, void *param) __asm__("sceSystemServiceLaunchWebBrowser");

/* The dialog's magic number encodes this block's address: it must not move. */
static WebDialogParam param __attribute__((aligned(16)));

static int open_dialog(const char *url, int mode, int user_id)
{
    memset(&param, 0, sizeof param);
    param.base.size = sizeof param.base;
    param.base.magic = (uint32_t)(ORBIS_COMMON_DIALOG_MAGIC_NUMBER + (uint64_t)(uintptr_t)&param.base);
    param.size = sizeof param;
    param.mode = mode;
    param.user_id = user_id;
    param.url = url;
    if (mode == 2) {
        param.width = 1920;
        param.height = 1080;
        param.header_width = 1920;
    }
    return sceWebBrowserDialogOpen(&param);
}

int web_open_in_browser_app(const char *url)
{
    int rc = launch_web_browser(url, NULL);
    log_line("Browser app launch: 0x%08x", (unsigned)rc);
    return rc;
}

WebResult web_open(const char *url, bool full_screen, int user_id)
{
    int rc = sceSysmoduleLoadModule(ORBIS_SYSMODULE_WEB_BROWSER_DIALOG);
    log_line("web dialog module: 0x%08x", (unsigned)rc);
    rc = sceWebBrowserDialogInitialize();
    log_line("web dialog init: 0x%08x", (unsigned)rc);
    if (rc != 0) {
        log_line("web dialog init failed; trying Browser app");
        return web_open_in_browser_app(url) == 0 ? WEB_HANDED_TO_BROWSER : WEB_FAILED;
    }
    int active_mode = full_screen ? 2 : 1;
    rc = open_dialog(url, active_mode, user_id);
    if (rc != 0 && full_screen) {
        log_line("full-screen web view: 0x%08x, trying the layout with a bar", (unsigned)rc);
        active_mode = 1;
        rc = open_dialog(url, active_mode, user_id);
    }
    if (rc != 0) {
        log_line("web view: 0x%08x, using the Browser app", (unsigned)rc);
        sceWebBrowserDialogTerminate();
        return web_open_in_browser_app(url) == 0 ? WEB_HANDED_TO_BROWSER : WEB_FAILED;
    }
    log_line("web view open (mode %d)", active_mode);

    /* Escape hatch for the full-screen view, which has no close button:
     * hold L3 + R3 (both sticks pressed). Whether the pad reaches this app
     * while the dialog has focus is not yet confirmed on a console; the PS
     * button always works. */
    int status;
    uint64_t held_since = 0;
    bool close_requested = false;
    bool pad_seen = false;
    while ((status = sceWebBrowserDialogUpdateStatus()) == ORBIS_COMMON_DIALOG_STATUS_RUNNING ||
           status == ORBIS_COMMON_DIALOG_STATUS_INITIALIZED) {
        uint32_t held = pad_held();
        if (held && !pad_seen) {
            pad_seen = true;
            log_line("pad input reaches the app while the web view is open");
        }
        if ((held & (PAD_L3 | PAD_R3)) == (PAD_L3 | PAD_R3)) {
            uint64_t now = sceKernelGetProcessTime();
            if (!held_since) held_since = now;
            if (!close_requested && now - held_since >= 480000) {
                close_requested = true;
                int close_rc = sceWebBrowserDialogClose();
                log_line("L3+R3 close: 0x%08x", (unsigned)close_rc);
            }
        } else {
            held_since = 0;
        }
        usleep(16000);
    }
    log_line("web view closed (status %d)", status);
    sceWebBrowserDialogTerminate();
    return WEB_CLOSED;
}
