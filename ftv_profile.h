#pragma once

#include <furi.h>
#include <furi_ble/profile_interface.h>

/* BLE profile that presents the Flipper as an Amazon Fire TV remote. */

typedef enum {
    FtvLinkSearching, /* advertising, nobody connected */
    FtvLinkConnected, /* TV opened a connection, not paired yet */
    FtvLinkPaired, /* encrypted, ready to use */
} FtvLink;

/* Called from the BLE event thread. pair_error is 0 unless pairing just failed. */
typedef void (*FtvLinkCallback)(FtvLink link, uint8_t pair_error, void* context);

typedef enum {
    FtvModeRemote, /* looks like Amazon's own remote */
    FtvModeKeyboard, /* plain keyboard, for "Other Bluetooth Devices" */
} FtvMode;

typedef struct {
    FtvMode mode;
    FtvLinkCallback callback;
    void* context;
} FtvProfileParams;

extern const FuriHalBleProfileTemplate* const ftv_profile;

/* False if the no-PIN pairing mode could not be enabled on this firmware. */
bool ftv_profile_no_pin_ready(void);

/* usage 0 means "released" */
bool ftv_profile_send_keyboard(FuriHalBleProfileBase* profile, uint8_t usage);
bool ftv_profile_send_consumer(FuriHalBleProfileBase* profile, uint16_t usage);
