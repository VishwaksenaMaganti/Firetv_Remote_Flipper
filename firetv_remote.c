#include "ftv_profile.h"
#include "ftv_ui.h"

#include <furi_hal_bt.h>
#include <bt/bt_service/bt.h>
#include <gui/gui.h>
#include <gui/view_dispatcher.h>
#include <notification/notification_messages.h>
#include <storage/storage.h>

#define TAG "FireTvRemote"

#define KEYS_PATH APP_DATA_PATH("firetv.keys")
/* Exists when keyboard mode is selected */
#define KEYBOARD_MODE_PATH APP_DATA_PATH("keyboard_mode")

/* The firmware slows advertising down after 60 s; restart it before that */
#define TICK_MS           (250)
#define ADV_REFRESH_TICKS (200)
#define KEY_TAP_MS        (40)
#define POWER_EXTRA_MS    (1500) /* on top of the normal long press */

typedef enum {
    KeyPageNone,
    KeyPageKeyboard,
    KeyPageConsumer,
} KeyPage;

typedef struct {
    KeyPage page;
    uint16_t usage;
} RemoteKey;

/* Same codes the real remote sends */
static const RemoteKey key_up = {KeyPageKeyboard, 0x52};
static const RemoteKey key_down = {KeyPageKeyboard, 0x51};
static const RemoteKey key_left = {KeyPageKeyboard, 0x50};
static const RemoteKey key_right = {KeyPageKeyboard, 0x4F};
static const RemoteKey key_select = {KeyPageKeyboard, 0x58};
static const RemoteKey key_enter = {KeyPageKeyboard, 0x28};
static const RemoteKey key_back = {KeyPageKeyboard, 0xF1};
static const RemoteKey key_home = {KeyPageConsumer, 0x0223};

static const RemoteKey key_menu = {KeyPageConsumer, 0x0040};
static const RemoteKey key_power = {KeyPageConsumer, 0x0030};
static const RemoteKey key_play = {KeyPageConsumer, 0x00CD};
static const RemoteKey key_rewind = {KeyPageConsumer, 0x00B4};
static const RemoteKey key_forward = {KeyPageConsumer, 0x00B3};
static const RemoteKey key_volume_up = {KeyPageConsumer, 0x00E9};
static const RemoteKey key_volume_down = {KeyPageConsumer, 0x00EA};
static const RemoteKey key_mute = {KeyPageConsumer, 0x00E2};

typedef enum {
    EventRedraw,
    EventNewPairing,
    EventSwitchMode,
} AppEvent;

typedef struct {
    Bt* bt;
    Gui* gui;
    NotificationApp* notifications;
    ViewDispatcher* view_dispatcher;
    View* view;
    FuriHalBleProfileBase* profile;
    FtvProfileParams params;
    /* Written by the BLE thread, read by the UI thread */
    volatile FtvLink link;
    volatile uint8_t pair_error;
    uint32_t searching_ticks;
    const RemoteKey* held;
    bool back_held; /* long press on the main screen, Home not sent yet */
    uint32_t back_held_since;
} App;

static void app_send(App* app, const RemoteKey* key, bool down) {
    if(!app->profile || app->link == FtvLinkSearching) return;
    const uint16_t usage = down ? key->usage : 0;
    bool ok = true;
    if(key->page == KeyPageKeyboard) {
        ok = ftv_profile_send_keyboard(app->profile, usage);
    } else if(key->page == KeyPageConsumer) {
        ok = ftv_profile_send_consumer(app->profile, usage);
    }
    if(!ok) FURI_LOG_W(TAG, "Key %04X not sent", key->usage);
}

static void app_tap(App* app, const RemoteKey* key) {
    app_send(app, key, true);
    furi_delay_ms(KEY_TAP_MS);
    app_send(app, key, false);
}

static void app_release_held(App* app) {
    if(app->held) {
        app_send(app, app->held, false);
        app->held = NULL;
    }
}

static void app_link_callback(FtvLink link, uint8_t pair_error, void* context) {
    App* app = context;
    app->link = link;
    if(pair_error) {
        app->pair_error = pair_error;
    } else if(link == FtvLinkPaired) {
        app->pair_error = 0;
    }
    view_dispatcher_send_custom_event(app->view_dispatcher, EventRedraw);
}

static bool app_start_profile(App* app) {
    app->link = FtvLinkSearching;
    app->searching_ticks = 0;
    app->profile = bt_profile_start(app->bt, ftv_profile, &app->params);
    if(!app->profile) return false;
    furi_hal_bt_start_advertising();
    return true;
}

static const RemoteKey* app_dpad_key(Page page, InputKey key) {
    const bool media = page == PageMedia;
    switch(key) {
    case InputKeyUp:
        return media ? &key_volume_up : &key_up;
    case InputKeyDown:
        return media ? &key_volume_down : &key_down;
    case InputKeyLeft:
        return media ? &key_rewind : &key_left;
    case InputKeyRight:
        return media ? &key_forward : &key_right;
    default:
        return NULL;
    }
}

static void app_set_page(App* app, Page page) {
    app_release_held(app);
    with_view_model(
        app->view,
        RemoteModel * model,
        {
            model->page = page;
            model->setting = 0;
            model->confirm = false;
        },
        true);
}

static void app_input_remote(App* app, Page page, const InputEvent* event) {
    const bool media = page == PageMedia;
    const RemoteKey* dpad = app_dpad_key(page, event->key);
    if(dpad) {
        /* Real press and release, so holding a direction repeats on the TV */
        if(event->type == InputTypePress) {
            app_release_held(app);
            app->held = dpad;
            app_send(app, dpad, true);
        } else if(event->type == InputTypeRelease) {
            app_release_held(app);
        }
    } else if(event->key == InputKeyOk) {
        if(event->type == InputTypeShort) {
            if(media) {
                app_tap(app, &key_play);
            } else {
                app_tap(app, app->params.mode == FtvModeKeyboard ? &key_enter : &key_select);
            }
        } else if(event->type == InputTypeLong) {
            if(media) {
                app_tap(app, &key_mute);
            } else {
                app_set_page(app, PageMedia);
            }
        }
    } else if(event->key == InputKeyBack) {
        if(event->type == InputTypeShort) {
            if(media) {
                app_set_page(app, PageNav);
            } else {
                app_tap(app, &key_back);
            }
        } else if(event->type == InputTypeLong) {
            if(media) {
                app_set_page(app, PageSettings);
            } else {
                /* Home if released soon, Power if held on */
                app->back_held = true;
                app->back_held_since = furi_get_tick();
            }
        } else if(event->type == InputTypeRepeat && app->back_held) {
            if(furi_get_tick() - app->back_held_since >= furi_ms_to_ticks(POWER_EXTRA_MS)) {
                app->back_held = false;
                with_view_model(app->view, RemoteModel * model, { model->power = true; }, true);
                app_tap(app, &key_power);
            }
        } else if(event->type == InputTypeRelease && app->back_held) {
            app->back_held = false;
            app_tap(app, &key_home);
        }
    }
}

static void app_input_settings(App* app, const InputEvent* event) {
    uint8_t setting = 0;
    bool confirm = false;
    with_view_model(
        app->view,
        RemoteModel * model,
        {
            setting = model->setting;
            confirm = model->confirm;
        },
        false);

    const bool step = event->type == InputTypeShort || event->type == InputTypeRepeat;
    if(event->key == InputKeyBack && event->type == InputTypeShort) {
        if(confirm) {
            with_view_model(app->view, RemoteModel * model, { model->confirm = false; }, true);
        } else {
            app_set_page(app, PageNav);
        }
    } else if((event->key == InputKeyUp || event->key == InputKeyDown) && step) {
        const uint8_t delta = event->key == InputKeyUp ? SettingCount - 1 : 1;
        with_view_model(
            app->view,
            RemoteModel * model,
            {
                model->setting = (setting + delta) % SettingCount;
                model->confirm = false;
            },
            true);
    } else if(event->key == InputKeyOk && event->type == InputTypeShort) {
        if(setting == SettingPower) {
            app_tap(app, &key_power);
        } else if(setting == SettingMenuKey) {
            app_tap(app, &key_menu);
        } else if(setting == SettingExit) {
            view_dispatcher_stop(app->view_dispatcher);
        } else if(!confirm) {
            /* Both remaining options erase the pairing, so ask first */
            with_view_model(app->view, RemoteModel * model, { model->confirm = true; }, true);
        } else {
            app_set_page(app, PageNav);
            view_dispatcher_send_custom_event(
                app->view_dispatcher,
                setting == SettingPairAgain ? EventNewPairing : EventSwitchMode);
        }
    }
}

static bool app_input_callback(InputEvent* event, void* context) {
    App* app = context;
    Page page = PageNav;
    with_view_model(
        app->view,
        RemoteModel * model,
        {
            page = model->page;
            if(event->type == InputTypePress) {
                model->pressed = event->key;
                model->long_press = false;
            } else if(event->type == InputTypeLong) {
                model->long_press = true;
            } else if(event->type == InputTypeRelease) {
                model->pressed = InputKeyMAX;
                model->long_press = false;
                model->power = false;
            }
        },
        true);
    if(page == PageSettings) {
        app_input_settings(app, event);
    } else {
        app_input_remote(app, page, event);
    }
    return true;
}

static void app_sync_model(App* app) {
    with_view_model(
        app->view,
        RemoteModel * model,
        {
            model->mode = app->params.mode;
            model->link = app->link;
            model->pair_error = app->pair_error;
        },
        true);
}

static void app_save_mode(FtvMode mode) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    if(mode == FtvModeKeyboard) {
        File* file = storage_file_alloc(storage);
        if(!storage_file_open(file, KEYBOARD_MODE_PATH, FSAM_WRITE, FSOM_CREATE_ALWAYS)) {
            FURI_LOG_E(TAG, "Mode not saved");
        }
        storage_file_close(file);
        storage_file_free(file);
    } else {
        storage_simply_remove(storage, KEYBOARD_MODE_PATH);
    }
    furi_record_close(RECORD_STORAGE);
}

static bool app_custom_event_callback(void* context, uint32_t event) {
    App* app = context;
    if(event == EventNewPairing || event == EventSwitchMode) {
        app->held = NULL;
        if(event == EventSwitchMode) {
            app->params.mode = app->params.mode == FtvModeRemote ? FtvModeKeyboard :
                                                                  FtvModeRemote;
            app_save_mode(app->params.mode);
        }
        bt_disconnect(app->bt);
        furi_delay_ms(200);
        bt_forget_bonded_devices(app->bt);
        app->pair_error = 0;
        if(!app_start_profile(app)) FURI_LOG_E(TAG, "Profile restart failed");
    }
    if(app->link == FtvLinkPaired) {
        notification_message(app->notifications, &sequence_set_only_blue_255);
    } else {
        notification_message(app->notifications, &sequence_reset_blue);
    }
    app_sync_model(app);
    return true;
}

static void app_tick_callback(void* context) {
    App* app = context;
    if(app->link != FtvLinkPaired) {
        /* Searching animation */
        with_view_model(app->view, RemoteModel * model, { model->frame++; }, true);
    }
    if(!app->profile || app->link != FtvLinkSearching) {
        app->searching_ticks = 0;
        return;
    }
    if(++app->searching_ticks >= ADV_REFRESH_TICKS) {
        app->searching_ticks = 0;
        furi_hal_bt_stop_advertising();
        furi_hal_bt_start_advertising();
    }
}

int32_t firetv_remote_app(void* p) {
    UNUSED(p);
    App* app = malloc(sizeof(App));
    app->params.callback = app_link_callback;
    app->params.context = app;

    app->bt = furi_record_open(RECORD_BT);
    app->gui = furi_record_open(RECORD_GUI);
    app->notifications = furi_record_open(RECORD_NOTIFICATION);

    app->view = view_alloc();
    view_allocate_model(app->view, ViewModelTypeLocking, sizeof(RemoteModel));
    with_view_model(app->view, RemoteModel * model, { model->pressed = InputKeyMAX; }, false);
    view_set_context(app->view, app);
    view_set_orientation(app->view, ViewOrientationVertical);
    view_set_draw_callback(app->view, ftv_ui_draw);
    view_set_input_callback(app->view, app_input_callback);

    app->view_dispatcher = view_dispatcher_alloc();
    view_dispatcher_set_event_callback_context(app->view_dispatcher, app);
    view_dispatcher_set_custom_event_callback(app->view_dispatcher, app_custom_event_callback);
    view_dispatcher_set_tick_event_callback(
        app->view_dispatcher, app_tick_callback, furi_ms_to_ticks(TICK_MS));
    view_dispatcher_add_view(app->view_dispatcher, 0, app->view);
    view_dispatcher_attach_to_gui(app->view_dispatcher, app->gui, ViewDispatcherTypeFullscreen);
    view_dispatcher_switch_to_view(app->view_dispatcher, 0);

    /* Keep our bond separate from the Flipper mobile app's */
    bt_disconnect(app->bt);
    furi_delay_ms(200);
    bt_keys_storage_set_storage_path(app->bt, KEYS_PATH);
    Storage* storage = furi_record_open(RECORD_STORAGE);
    const bool first_run = !storage_file_exists(storage, KEYS_PATH);
    if(storage_file_exists(storage, KEYBOARD_MODE_PATH)) app->params.mode = FtvModeKeyboard;
    furi_record_close(RECORD_STORAGE);
    /* Creates an empty store at KEYS_PATH; the default store is not touched */
    if(first_run) bt_forget_bonded_devices(app->bt);

    if(app_start_profile(app)) {
        app_sync_model(app);
        notification_message(app->notifications, &sequence_display_backlight_enforce_on);
        view_dispatcher_run(app->view_dispatcher);
        app_release_held(app);
        notification_message(app->notifications, &sequence_display_backlight_enforce_auto);
        notification_message(app->notifications, &sequence_reset_blue);
    } else {
        FURI_LOG_E(TAG, "Could not start Bluetooth");
    }

    /* Always hand Bluetooth back to the normal Flipper profile */
    bt_disconnect(app->bt);
    furi_delay_ms(200);
    bt_keys_storage_set_default_path(app->bt);
    if(!bt_profile_restore_default(app->bt)) FURI_LOG_E(TAG, "Default profile not restored");

    view_dispatcher_remove_view(app->view_dispatcher, 0);
    view_dispatcher_free(app->view_dispatcher);
    view_free(app->view);
    furi_record_close(RECORD_NOTIFICATION);
    furi_record_close(RECORD_GUI);
    furi_record_close(RECORD_BT);
    free(app);
    return 0;
}
