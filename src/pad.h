/* SPDX-License-Identifier: GPL-3.0-only */
#pragma once
#include <stdint.h>
#include <orbis/Pad.h>

enum {
    PAD_UP = ORBIS_PAD_BUTTON_UP, PAD_DOWN = ORBIS_PAD_BUTTON_DOWN,
    PAD_LEFT = ORBIS_PAD_BUTTON_LEFT, PAD_RIGHT = ORBIS_PAD_BUTTON_RIGHT,
    PAD_CROSS = ORBIS_PAD_BUTTON_CROSS, PAD_CIRCLE = ORBIS_PAD_BUTTON_CIRCLE,
    PAD_SQUARE = ORBIS_PAD_BUTTON_SQUARE, PAD_TRIANGLE = ORBIS_PAD_BUTTON_TRIANGLE,
    PAD_OPTIONS = ORBIS_PAD_BUTTON_OPTIONS, PAD_L1 = ORBIS_PAD_BUTTON_L1, PAD_R1 = ORBIS_PAD_BUTTON_R1,
    PAD_L3 = ORBIS_PAD_BUTTON_L3, PAD_R3 = ORBIS_PAD_BUTTON_R3
};

int pad_open(int user_id);
void pad_close(void);
/* Buttons held now, with the left stick folded into the D-pad bits. */
uint32_t pad_held(void);
/* Buttons that went down since the last call, with key repeat for the D-pad. */
uint32_t pad_pressed(void);
