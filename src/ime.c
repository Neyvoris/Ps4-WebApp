/* SPDX-License-Identifier: GPL-3.0-only
 * The IME dialog works in UTF-16 (2-byte units), not the 4-byte wchar_t of
 * the OpenOrbis headers, so buffers are uint16_t and cast. Same approach as
 * bucanero/apollo-ps4 source/dialog.c. */
#include <stddef.h>
#include <stdint.h>
#include "ime.h"
#include "log.h"
#include <orbis/ImeDialog.h>
#include <orbis/Sysmodule.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

enum { MAX_TEXT = 500 };
static uint16_t text16[MAX_TEXT + 1];
static uint16_t title16[64];

static void to_utf16(const char *s, uint16_t *out, size_t count)
{
    size_t i = 0;
    for (; s[i] && i + 1 < count; ++i) out[i] = (unsigned char)s[i] < 0x80 ? (uint16_t)s[i] : '?';
    out[i] = 0;
}

int ime_ask_url(int user_id, const char *title, char *out, size_t size)
{
    sceSysmoduleLoadModule(ORBIS_SYSMODULE_IME_DIALOG);
    memset(text16, 0, sizeof text16);
    to_utf16(title, title16, sizeof title16 / sizeof *title16);

    OrbisImeDialogSetting setting;
    memset(&setting, 0, sizeof setting);
    setting.userId = (uint32_t)user_id;
    setting.type = ORBIS_TYPE_TYPE_URL;
    setting.enterLabel = ORBIS_BUTTON_LABEL_GO;
    setting.maxTextLength = MAX_TEXT;
    setting.inputTextBuffer = (wchar_t *)text16;
    setting.title = (const wchar_t *)title16;
    setting.posx = 1920 / 2;
    setting.posy = 1080 / 2;
    setting.horizontalAlignment = ORBIS_H_CENTER;
    setting.verticalAlignment = ORBIS_V_CENTER;

    int rc = sceImeDialogInit(&setting, NULL);
    if (rc < 0) {
        log_line("sceImeDialogInit: 0x%08x", (unsigned)rc);
        return rc;
    }
    while (sceImeDialogGetStatus() == ORBIS_DIALOG_STATUS_RUNNING) usleep(16000);

    OrbisDialogResult result;
    memset(&result, 0, sizeof result);
    sceImeDialogGetResult(&result);
    sceImeDialogTerm();
    if (result.endstatus != ORBIS_DIALOG_OK) return 0;

    size_t n = 0;
    for (size_t i = 0; text16[i] && n + 1 < size; ++i)
        if (text16[i] > 0x20 && text16[i] < 0x7F) out[n++] = (char)text16[i]; /* addresses are ASCII */
    out[n] = 0;
    return n > 0;
}
