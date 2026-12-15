/* SPDX-License-Identifier: GPL-3.0-only
 * VideoOut set-up follows Neyvoris/steam-remote-play-ps4 src/screen.c. */
#include "screen.h"
#include "font8x8.h"
#include "log.h"
#include <orbis/GnmDriver.h>
#include <orbis/Sysmodule.h>
#include <orbis/VideoOut.h>
#include <orbis/libkernel.h>
#include <stddef.h>
#include <string.h>

enum { BUFFERS = 2 };
static const size_t alignment = 0x200000;

static int handle = -1;
static void *memory;
static off_t memory_offset;
static int reserved;
static size_t buffer_size;
static uint32_t *buffers[BUFFERS];
static uint32_t *fb;
static unsigned current;
static int64_t flip_arg = 1;
static int64_t buffer_flip[BUFFERS];
static int width = 1280, height = 720;

static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

static int register_buffers(int w, int h)
{
    size_t pixels = (size_t)w * h * sizeof(uint32_t);
    buffer_size = (pixels + alignment - 1) & ~(alignment - 1);
    int rc = sceKernelAllocateDirectMemory(0, sceKernelGetDirectMemorySize(), BUFFERS * buffer_size,
                                           alignment, 3, &memory_offset);
    if (rc < 0) return rc;
    reserved = 1;
    rc = sceKernelMapDirectMemory(&memory, BUFFERS * buffer_size, 0x33, 0, memory_offset, alignment);
    if (rc < 0) return rc;
    for (unsigned i = 0; i < BUFFERS; ++i) {
        buffers[i] = (uint32_t *)((char *)memory + i * buffer_size);
        buffer_flip[i] = 0;
    }
    OrbisVideoOutBufferAttribute attr;
    memset(&attr, 0, sizeof attr);
    sceVideoOutSetBufferAttribute(&attr, ORBIS_VIDEO_OUT_PIXEL_FORMAT_A8B8G8R8_SRGB,
                                  ORBIS_VIDEO_OUT_TILING_MODE_LINEAR, ORBIS_VIDEO_OUT_ASPECT_RATIO_16_9,
                                  w, h, w);
    rc = sceVideoOutRegisterBuffers(handle, 0, (void *const *)buffers, BUFFERS, &attr);
    if (rc >= 0) {
        width = w;
        height = h;
    }
    return rc;
}

static void release(void)
{
    if (memory) sceKernelMunmap(memory, BUFFERS * buffer_size);
    if (reserved) sceKernelReleaseDirectMemory(memory_offset, BUFFERS * buffer_size);
    memory = NULL;
    reserved = 0;
    fb = NULL;
}

int screen_open(void)
{
    if (handle >= 0) return 0;
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_VIDEO_OUT);
    handle = sceVideoOutOpen(ORBIS_VIDEO_USER_MAIN, ORBIS_VIDEO_OUT_BUS_MAIN, 0, NULL);
    if (handle < 0) {
        log_line("sceVideoOutOpen: 0x%08x", (unsigned)handle);
        return handle;
    }
    OrbisVideoOutResolutionStatus res;
    memset(&res, 0, sizeof res);
    int want_1080 = sceVideoOutGetResolutionStatus(handle, &res) < 0 || !res.height || res.height >= 1080;
    int rc = want_1080 ? register_buffers(1920, 1080) : -1;
    if (rc < 0) {
        release();
        rc = register_buffers(1280, 720);
    }
    if (rc < 0) {
        log_line("VideoOut buffers: 0x%08x", (unsigned)rc);
        screen_close();
        return rc;
    }
    log_line("VideoOut open at %dx%d", width, height);
    return 0;
}

void screen_close(void)
{
    if (handle >= 0) sceVideoOutClose(handle);
    handle = -1;
    release();
}

int screen_is_open(void) { return handle >= 0; }

int screen_begin(void)
{
    if (handle < 0) return 0;
    OrbisVideoOutFlipStatus status;
    memset(&status, 0, sizeof status);
    int64_t shown = 0;
    if (sceVideoOutGetFlipStatus(handle, &status) >= 0) shown = status.flipArg;
    for (unsigned i = 0; i < BUFFERS; ++i) {
        unsigned n = (current + 1 + i) % BUFFERS;
        /* Draw only into a buffer that is neither on screen nor queued. */
        if (buffer_flip[n] == 0 || buffer_flip[n] < shown) {
            current = n;
            fb = buffers[n];
            return 1;
        }
    }
    return 0;
}

void screen_present(void)
{
    if (handle < 0 || !fb) return;
    if (sceVideoOutSubmitFlip(handle, (int)current, ORBIS_VIDEO_OUT_FLIP_VSYNC, flip_arg) >= 0)
        buffer_flip[current] = flip_arg++;
    sceGnmSubmitDone();
    fb = NULL;
}

void draw_clear(uint32_t color)
{
    if (!fb) return;
    size_t n = (size_t)width * height;
    for (size_t i = 0; i < n; ++i) fb[i] = color;
}

void draw_rect(int x, int y, int w, int h, uint32_t color)
{
    if (!fb) return;
    int left = clamp(x, 0, UI_WIDTH) * width / UI_WIDTH;
    int right = clamp(x + w, 0, UI_WIDTH) * width / UI_WIDTH;
    int top = clamp(y, 0, UI_HEIGHT) * height / UI_HEIGHT;
    int bottom = clamp(y + h, 0, UI_HEIGHT) * height / UI_HEIGHT;
    for (int row = top; row < bottom; ++row) {
        uint32_t *line = fb + (size_t)row * width;
        for (int col = left; col < right; ++col) line[col] = color;
    }
}

void draw_frame(int x, int y, int w, int h, int t, uint32_t color)
{
    draw_rect(x, y, w, t, color);
    draw_rect(x, y + h - t, w, t, color);
    draw_rect(x, y, t, h, color);
    draw_rect(x + w - t, y, t, h, color);
}

int text_width(int scale, const char *text)
{
    return (int)strlen(text) * 8 * scale;
}

void draw_text(int x, int y, int scale, uint32_t color, const char *text, int max_w)
{
    if (!fb) return;
    /* Glyph pixels are mapped straight to buffer pixels so text stays sharp. */
    int limit = max_w > 0 ? x + max_w : UI_WIDTH;
    for (const unsigned char *c = (const unsigned char *)text; *c; ++c, x += 8 * scale) {
        if (x + 8 * scale > limit) break;
        const char *glyph = font8x8_basic[*c < 128 ? *c : '?'];
        for (int gy = 0; gy < 8; ++gy) {
            int top = (y + gy * scale) * height / UI_HEIGHT;
            int bottom = (y + (gy + 1) * scale) * height / UI_HEIGHT;
            for (int gx = 0; gx < 8; ++gx) {
                if (!(glyph[gy] & (1 << gx))) continue;
                int left = (x + gx * scale) * width / UI_WIDTH;
                int right = (x + (gx + 1) * scale) * width / UI_WIDTH;
                for (int row = clamp(top, 0, height); row < clamp(bottom, 0, height); ++row)
                    for (int col = clamp(left, 0, width); col < clamp(right, 0, width); ++col)
                        fb[(size_t)row * width + col] = color;
            }
        }
    }
}
