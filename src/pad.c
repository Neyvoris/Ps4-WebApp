/* SPDX-License-Identifier: GPL-3.0-only */
#include "pad.h"
#include "log.h"
#include <orbis/Sysmodule.h>
#include <orbis/libkernel.h>
#include <string.h>

static int handle = -1;
static uint32_t previous;
static uint64_t repeat_at;
static const uint32_t directions = PAD_UP | PAD_DOWN | PAD_LEFT | PAD_RIGHT;

int pad_open(int user_id)
{
    sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_PAD);
    int rc = scePadInit();
    if (rc < 0) {
        log_line("scePadInit: 0x%08x", (unsigned)rc);
        return rc;
    }
    handle = scePadOpen(user_id, ORBIS_PAD_PORT_TYPE_STANDARD, 0, NULL);
    if (handle < 0) log_line("scePadOpen: 0x%08x", (unsigned)handle);
    return handle < 0 ? handle : 0;
}

void pad_close(void)
{
    if (handle >= 0) scePadClose(handle);
    handle = -1;
}

uint32_t pad_held(void)
{
    if (handle < 0) return 0;
    OrbisPadData data;
    memset(&data, 0, sizeof data);
    if (scePadReadState(handle, &data) < 0 || !data.connected) return 0;
    uint32_t b = data.buttons;
    if (data.leftStick.x < 40) b |= PAD_LEFT;
    if (data.leftStick.x > 215) b |= PAD_RIGHT;
    if (data.leftStick.y < 40) b |= PAD_UP;
    if (data.leftStick.y > 215) b |= PAD_DOWN;
    return b;
}

uint32_t pad_pressed(void)
{
    uint32_t now = pad_held();
    uint32_t pressed = now & ~previous;
    uint64_t t = sceKernelGetProcessTime(); /* microseconds */
    if (pressed & directions) {
        repeat_at = t + 400000;
    } else if ((now & directions) && t >= repeat_at) {
        pressed |= now & directions;
        repeat_at = t + 120000;
    }
    previous = now;
    return pressed;
}
