#pragma once

#include "ftv_profile.h"

#include <gui/canvas.h>
#include <input/input.h>

/* Screens, drawn upright: 64 wide, 128 tall */

typedef enum {
    PageNav,
    PageMedia,
    PageSettings,
} Page;

typedef enum {
    SettingPower,
    SettingMenuKey,
    SettingPairAgain,
    SettingMode,
    SettingExit,
    SettingCount,
} Setting;

typedef struct {
    FtvMode mode;
    FtvLink link;
    uint8_t pair_error;
    Page page;
    uint8_t setting;
    bool confirm; /* the selected setting is waiting for a second OK */
    InputKey pressed; /* InputKeyMAX when nothing is pressed */
    bool long_press; /* the pressed key has been held */
    bool power; /* Back was held long enough to send Power */
    uint8_t frame; /* animation counter */
} RemoteModel;

void ftv_ui_draw(Canvas* canvas, void* model);
