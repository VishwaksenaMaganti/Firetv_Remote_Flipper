#include "ftv_ui.h"

#define SCREEN_W (64)

#define PAD_X     (32)
#define PAD_Y     (57)
#define PAD_R     (28)
#define PAD_OK_R  (10)
#define PAD_ARROW (19) /* distance of the symbols from the centre */

#define PILL_Y (92)
#define PILL_W (30)
#define PILL_H (17)

/* ---- Icons, all centred on x, y ---- */

/* canvas_draw_triangle() only draws the outline. x, y is the middle of the base. */
static void draw_solid_triangle(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    int32_t base,
    int32_t height,
    CanvasDirection dir) {
    for(int32_t i = 0; i < height; i++) {
        const int32_t half = (base / 2) * (height - 1 - i) / (height - 1);
        if(dir == CanvasDirectionBottomToTop) {
            canvas_draw_line(canvas, x - half, y - i, x + half, y - i);
        } else if(dir == CanvasDirectionTopToBottom) {
            canvas_draw_line(canvas, x - half, y + i, x + half, y + i);
        } else if(dir == CanvasDirectionLeftToRight) {
            canvas_draw_line(canvas, x + i, y - half, x + i, y + half);
        } else {
            canvas_draw_line(canvas, x - i, y - half, x - i, y + half);
        }
    }
}

static void icon_bluetooth(Canvas* canvas, int32_t x, int32_t y) {
    canvas_draw_line(canvas, x, y - 4, x, y + 4);
    canvas_draw_line(canvas, x, y - 4, x + 2, y - 2);
    canvas_draw_line(canvas, x + 2, y - 2, x - 2, y + 2);
    canvas_draw_line(canvas, x, y + 4, x + 2, y + 2);
    canvas_draw_line(canvas, x + 2, y + 2, x - 2, y - 2);
}

static void icon_bluetooth_big(Canvas* canvas, int32_t x, int32_t y) {
    for(int32_t i = 0; i < 2; i++) {
        canvas_draw_line(canvas, x + i, y - 8, x + i, y + 8);
        canvas_draw_line(canvas, x + i, y - 8, x + 4 + i, y - 4);
        canvas_draw_line(canvas, x + 4 + i, y - 4, x - 4 + i, y + 4);
        canvas_draw_line(canvas, x + i, y + 8, x + 4 + i, y + 4);
        canvas_draw_line(canvas, x + 4 + i, y + 4, x - 4 + i, y - 4);
    }
}

static void icon_back(Canvas* canvas, int32_t x, int32_t y) {
    draw_solid_triangle(canvas, x - 2, y - 2, 7, 4, CanvasDirectionRightToLeft);
    canvas_draw_line(canvas, x - 2, y - 2, x + 3, y - 2);
    canvas_draw_line(canvas, x + 4, y - 1, x + 5, y);
    canvas_draw_line(canvas, x + 5, y, x + 5, y + 2);
    canvas_draw_line(canvas, x + 4, y + 3, x + 3, y + 4);
    canvas_draw_line(canvas, x - 2, y + 4, x + 3, y + 4);
}

static void icon_home(Canvas* canvas, int32_t x, int32_t y) {
    for(int32_t i = 0; i <= 5; i++) {
        canvas_draw_line(canvas, x - i, y - 5 + i, x + i, y - 5 + i);
    }
    canvas_draw_box(canvas, x - 4, y + 1, 3, 4);
    canvas_draw_box(canvas, x + 2, y + 1, 3, 4);
    canvas_draw_line(canvas, x - 1, y + 1, x + 1, y + 1);
}

static void icon_power(Canvas* canvas, int32_t x, int32_t y) {
    canvas_draw_circle(canvas, x, y + 1, 5);
    canvas_draw_circle(canvas, x, y + 1, 4);
    /* Gap at the top with the stem inside it */
    canvas_invert_color(canvas);
    canvas_draw_box(canvas, x - 2, y - 5, 5, 4);
    canvas_invert_color(canvas);
    canvas_draw_box(canvas, x, y - 6, 1, 7);
}

static void icon_play_pause(Canvas* canvas, int32_t x, int32_t y) {
    draw_solid_triangle(canvas, x - 5, y, 9, 5, CanvasDirectionLeftToRight);
    canvas_draw_box(canvas, x + 1, y - 4, 2, 9);
    canvas_draw_box(canvas, x + 5, y - 4, 2, 9);
}

static void icon_seek(Canvas* canvas, int32_t x, int32_t y, bool forward) {
    const CanvasDirection dir = forward ? CanvasDirectionLeftToRight : CanvasDirectionRightToLeft;
    draw_solid_triangle(canvas, forward ? x - 4 : x, y, 7, 4, dir);
    draw_solid_triangle(canvas, forward ? x : x + 4, y, 7, 4, dir);
}

static void icon_plus_minus(Canvas* canvas, int32_t x, int32_t y, bool plus) {
    canvas_draw_box(canvas, x - 4, y - 1, 9, 2);
    if(plus) canvas_draw_box(canvas, x - 1, y - 4, 2, 8);
}

static void icon_mute(Canvas* canvas, int32_t x, int32_t y) {
    canvas_draw_box(canvas, x - 5, y - 1, 2, 3);
    canvas_draw_line(canvas, x - 3, y - 2, x - 3, y + 2);
    canvas_draw_line(canvas, x - 2, y - 3, x - 2, y + 3);
    canvas_draw_line(canvas, x - 1, y - 4, x - 1, y + 4);
    canvas_draw_line(canvas, x + 2, y - 2, x + 6, y + 2);
    canvas_draw_line(canvas, x + 2, y + 2, x + 6, y - 2);
}

static void icon_pad(Canvas* canvas, int32_t x, int32_t y) {
    draw_solid_triangle(canvas, x, y - 3, 5, 3, CanvasDirectionBottomToTop);
    draw_solid_triangle(canvas, x, y + 3, 5, 3, CanvasDirectionTopToBottom);
    draw_solid_triangle(canvas, x - 3, y, 5, 3, CanvasDirectionRightToLeft);
    draw_solid_triangle(canvas, x + 3, y, 5, 3, CanvasDirectionLeftToRight);
}

static void icon_list(Canvas* canvas, int32_t x, int32_t y) {
    for(int32_t i = -1; i <= 1; i++) {
        canvas_draw_box(canvas, x - 5, y - 1 + i * 4, 2, 2);
        canvas_draw_box(canvas, x - 1, y - 1 + i * 4, 7, 2);
    }
}

/* ---- Building blocks ---- */

static void draw_header(Canvas* canvas, const RemoteModel* model, const char* title) {
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_rbox(canvas, 0, 0, SCREEN_W, 14, 3);
    canvas_set_color(canvas, ColorWhite);
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 4, 11, title);
    /* Solid when connected, blinking while looking for the TV */
    if(model->link == FtvLinkPaired || (model->frame & 2)) {
        icon_bluetooth(canvas, SCREEN_W - 8, 7);
    }
    canvas_set_color(canvas, ColorBlack);
}

/* Fill the pressed quarter of the ring */
static void draw_pad_wedge(Canvas* canvas, InputKey key) {
    const int32_t outer = (PAD_R - 3) * (PAD_R - 3);
    for(int32_t along = 1; along <= PAD_R - 3; along++) {
        int32_t half = 0;
        while(half < along - 1 && (half + 1) * (half + 1) + along * along <= outer) half++;
        if(key == InputKeyUp) {
            canvas_draw_line(
                canvas, PAD_X - half, PAD_Y - along, PAD_X + half, PAD_Y - along);
        } else if(key == InputKeyDown) {
            canvas_draw_line(
                canvas, PAD_X - half, PAD_Y + along, PAD_X + half, PAD_Y + along);
        } else if(key == InputKeyLeft) {
            canvas_draw_line(
                canvas, PAD_X - along, PAD_Y - half, PAD_X - along, PAD_Y + half);
        } else if(key == InputKeyRight) {
            canvas_draw_line(
                canvas, PAD_X + along, PAD_Y - half, PAD_X + along, PAD_Y + half);
        }
    }
}

static void draw_pad_symbol(Canvas* canvas, bool media, InputKey key) {
    switch(key) {
    case InputKeyUp:
        if(media) {
            icon_plus_minus(canvas, PAD_X, PAD_Y - PAD_ARROW, true);
        } else {
            draw_solid_triangle(
                canvas, PAD_X, PAD_Y - PAD_ARROW + 2, 9, 5, CanvasDirectionBottomToTop);
        }
        break;
    case InputKeyDown:
        if(media) {
            icon_plus_minus(canvas, PAD_X, PAD_Y + PAD_ARROW, false);
        } else {
            draw_solid_triangle(
                canvas, PAD_X, PAD_Y + PAD_ARROW - 2, 9, 5, CanvasDirectionTopToBottom);
        }
        break;
    case InputKeyLeft:
        if(media) {
            icon_seek(canvas, PAD_X - PAD_ARROW, PAD_Y, false);
        } else {
            draw_solid_triangle(
                canvas, PAD_X - PAD_ARROW + 2, PAD_Y, 9, 5, CanvasDirectionRightToLeft);
        }
        break;
    case InputKeyRight:
        if(media) {
            icon_seek(canvas, PAD_X + PAD_ARROW, PAD_Y, true);
        } else {
            draw_solid_triangle(
                canvas, PAD_X + PAD_ARROW - 2, PAD_Y, 9, 5, CanvasDirectionLeftToRight);
        }
        break;
    default:
        break;
    }
}

static void draw_pad(Canvas* canvas, const RemoteModel* model) {
    const bool media = model->page == PageMedia;

    canvas_draw_circle(canvas, PAD_X, PAD_Y, PAD_R);
    canvas_draw_circle(canvas, PAD_X, PAD_Y, PAD_R - 1);

    draw_pad_wedge(canvas, model->pressed);
    for(InputKey key = InputKeyUp; key <= InputKeyLeft; key++) {
        canvas_set_color(canvas, key == model->pressed ? ColorWhite : ColorBlack);
        draw_pad_symbol(canvas, media, key);
    }

    /* Centre button */
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_disc(canvas, PAD_X, PAD_Y, PAD_OK_R + 2);
    canvas_set_color(canvas, ColorBlack);
    const bool ok_pressed = model->pressed == InputKeyOk;
    if(ok_pressed) {
        canvas_draw_disc(canvas, PAD_X, PAD_Y, PAD_OK_R);
        canvas_set_color(canvas, ColorWhite);
    } else {
        canvas_draw_circle(canvas, PAD_X, PAD_Y, PAD_OK_R);
    }
    if(media) {
        icon_play_pause(canvas, PAD_X, PAD_Y);
    } else {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(canvas, PAD_X + 1, PAD_Y + 1, AlignCenter, AlignCenter, "OK");
    }
    canvas_set_color(canvas, ColorBlack);
}

typedef void (*IconDraw)(Canvas* canvas, int32_t x, int32_t y);

static void draw_pill(Canvas* canvas, int32_t x, IconDraw icon, const char* caption, bool pressed) {
    if(pressed) {
        canvas_draw_rbox(canvas, x, PILL_Y, PILL_W, PILL_H, 6);
        canvas_set_color(canvas, ColorWhite);
    } else {
        canvas_draw_rframe(canvas, x, PILL_Y, PILL_W, PILL_H, 6);
    }
    icon(canvas, x + PILL_W / 2, PILL_Y + PILL_H / 2);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, x + PILL_W / 2, PILL_Y + PILL_H + 2, AlignCenter, AlignTop, caption);
}

static void draw_footer(Canvas* canvas, IconDraw icon) {
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 5, 126, "Hold OK");
    icon(canvas, 53, 122);
}

static void draw_status(Canvas* canvas, const RemoteModel* model) {
    char text[20];
    if(!ftv_profile_no_pin_ready()) {
        strlcpy(text, "PIN mode", sizeof(text));
    } else if(model->power) {
        strlcpy(text, "Power", sizeof(text));
    } else if(model->page == PageNav && model->pressed == InputKeyBack && model->long_press) {
        strlcpy(text, "Keep: power", sizeof(text));
    } else if(model->link == FtvLinkPaired) {
        strlcpy(text, model->page == PageMedia ? "Media" : "Connected", sizeof(text));
    } else if(model->link == FtvLinkConnected) {
        strlcpy(text, "Connecting", sizeof(text));
    } else if(model->pair_error) {
        snprintf(text, sizeof(text), "Failed (%02X)", model->pair_error);
    } else {
        strlcpy(text, "Searching", sizeof(text));
    }
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, PAD_X, 17, AlignCenter, AlignTop, text);
}

/* Ripples spreading from a Bluetooth symbol */
static void draw_searching(Canvas* canvas, const RemoteModel* model) {
    icon_bluetooth_big(canvas, PAD_X, PAD_Y);
    for(int32_t r = 12 + (model->frame % 4) * 2; r <= PAD_R; r += 8) {
        canvas_draw_circle(canvas, PAD_X, PAD_Y, r);
    }
}

/* ---- Pages ---- */

static void draw_remote(Canvas* canvas, const RemoteModel* model) {
    draw_header(canvas, model, model->mode == FtvModeKeyboard ? "Keyboard" : "Fire TV");
    draw_status(canvas, model);
    if(model->link == FtvLinkSearching) {
        draw_searching(canvas, model);
    } else {
        draw_pad(canvas, model);
    }

    const bool back = model->pressed == InputKeyBack;
    const bool tap = back && !model->long_press;
    const bool hold = back && model->long_press;
    if(model->page == PageMedia) {
        draw_pill(canvas, 1, icon_pad, "Tap", tap);
        draw_pill(canvas, 33, icon_list, "Hold", hold);
        draw_footer(canvas, icon_mute);
    } else {
        draw_pill(canvas, 1, icon_back, "Tap", tap);
        draw_pill(canvas, 33, model->power ? icon_power : icon_home, "Hold", hold);
        draw_footer(canvas, icon_play_pause);
    }
}

static void draw_settings(Canvas* canvas, const RemoteModel* model) {
    draw_header(canvas, model, "Options");
    for(uint8_t i = 0; i < SettingCount; i++) {
        const char* label = "";
        switch(i) {
        case SettingPower:
            label = "Power";
            break;
        case SettingMenuKey:
            label = "Menu key";
            break;
        case SettingPairAgain:
            label = "Pair again";
            break;
        case SettingMode:
            label = model->mode == FtvModeKeyboard ? "TV remote" : "Keyboard";
            break;
        case SettingExit:
            label = "Exit app";
            break;
        }
        const bool selected = i == model->setting;
        const int32_t y = 16 + i * 16;
        if(selected) {
            canvas_draw_rbox(canvas, 0, y, SCREEN_W, 15, 4);
            canvas_set_color(canvas, ColorWhite);
            if(model->confirm) label = "Sure? OK";
        }
        canvas_set_font(canvas, selected ? FontPrimary : FontSecondary);
        canvas_draw_str(canvas, 5, y + 11, label);
        canvas_set_color(canvas, ColorBlack);
    }

    canvas_set_font(canvas, FontSecondary);
    if(model->confirm) {
        canvas_draw_str_aligned(canvas, PAD_X, 98, AlignCenter, AlignTop, "This erases");
        canvas_draw_str_aligned(canvas, PAD_X, 107, AlignCenter, AlignTop, "the pairing");
    }
    icon_back(canvas, 11, 122);
    canvas_draw_str(canvas, 22, 126, "Back");
}

void ftv_ui_draw(Canvas* canvas, void* context) {
    const RemoteModel* model = context;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    if(model->page == PageSettings) {
        draw_settings(canvas, model);
    } else {
        draw_remote(canvas, model);
    }
}
