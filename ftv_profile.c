#include "ftv_profile.h"

#include <furi_ble/event_dispatcher.h>
#include <furi_ble/gatt.h>
#include <furi_hal_version.h>
#include <ble/core/ble_defs.h>

#define TAG "FireTvRemote"

/* Identity of a real Alexa Voice Remote (0171:0414), taken from public captures. */
#define FTV_NAME       "AR"
#define FTV_APPEARANCE (0x0180) /* Generic Remote Control */

static const uint8_t ftv_mfg_data[] = {0x71, 0x01, 0x04, 0x14, 0x02, 0x7D, 0x00, 0x00, 0x08};
static const uint8_t ftv_pnp_id[] = {0x02, 0x71, 0x01, 0x14, 0x04, 0x58, 0x00};
static const char ftv_manufacturer[] = "Amazon";

/* Keyboard mode: honest generic identity */
#define KBD_NAME       "Flipper Remote"
#define KBD_APPEARANCE (0x03C1)
static const uint8_t kbd_pnp_id[] = {0x02, 0x83, 0x04, 0x40, 0x57, 0x00, 0x01};
static const char kbd_manufacturer[] = "Flipper";

/* The keyboard and consumer collections of the real remote, byte for byte. */
static const uint8_t ftv_report_map[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x05, 0x07, 0x85, 0x01, 0x95, 0x03, 0x75, 0x08,
    0x15, 0x00, 0x25, 0xFF, 0x19, 0x00, 0x29, 0xFF, 0x81, 0x00, 0xC0,
    0x05, 0x0C, 0x09, 0x01, 0xA1, 0x01, 0x85, 0x02, 0x95, 0x02, 0x75, 0x10, 0x15, 0x00,
    0x26, 0x9C, 0x02, 0x19, 0x00, 0x2A, 0x9C, 0x02, 0x81, 0x00, 0xC0,
};

#define FTV_KEYBOARD_REPORT_LEN (3)
#define FTV_CONSUMER_REPORT_LEN (4)

static const uint8_t ftv_protocol_mode[] = {0x01}; /* report protocol */
static const uint8_t ftv_hid_info[] = {0x11, 0x01, 0x00, 0x03};
static const uint8_t ftv_zeros[4] = {0};
static const uint8_t ftv_battery_level[] = {100};
static const uint8_t ftv_ref_keyboard[] = {0x01, 0x01}; /* report id, input */
static const uint8_t ftv_ref_consumer[] = {0x02, 0x01};

static bool ftv_report_ref_cb(const void* context, const uint8_t** data, uint16_t* data_len) {
    *data_len = 2;
    if(data) *data = context;
    return false;
}

static BleGattCharacteristicDescriptorParams ftv_desc_keyboard = {
    .uuid_type = UUID_TYPE_16,
    .uuid.Char_UUID_16 = 0x2908,
    .max_length = 2,
    .data_callback.fn = ftv_report_ref_cb,
    .data_callback.context = ftv_ref_keyboard,
    .security_permissions = ATTR_PERMISSION_NONE,
    .access_permissions = ATTR_ACCESS_READ_WRITE,
    .gatt_evt_mask = GATT_DONT_NOTIFY_EVENTS,
    .is_variable = CHAR_VALUE_LEN_CONSTANT,
};

static BleGattCharacteristicDescriptorParams ftv_desc_consumer = {
    .uuid_type = UUID_TYPE_16,
    .uuid.Char_UUID_16 = 0x2908,
    .max_length = 2,
    .data_callback.fn = ftv_report_ref_cb,
    .data_callback.context = ftv_ref_consumer,
    .security_permissions = ATTR_PERMISSION_NONE,
    .access_permissions = ATTR_ACCESS_READ_WRITE,
    .gatt_evt_mask = GATT_DONT_NOTIFY_EVENTS,
    .is_variable = CHAR_VALUE_LEN_CONSTANT,
};

/* No characteristic asks for authentication: that would force a PIN. */
#define FTV_CHAR(label, uuid16, value, len, props, mask, desc) \
    {                                                          \
        .name = label,                                         \
        .descriptor_params = desc,                             \
        .data_prop_type = FlipperGattCharacteristicDataFixed,  \
        .data.fixed.ptr = (const uint8_t*)(value),             \
        .data.fixed.length = (len),                            \
        .uuid.Char_UUID_16 = (uuid16),                         \
        .uuid_type = UUID_TYPE_16,                             \
        .char_properties = (props),                            \
        .security_permissions = ATTR_PERMISSION_NONE,          \
        .gatt_evt_mask = (mask),                               \
        .is_variable = CHAR_VALUE_LEN_CONSTANT,                \
    }

enum {
    HidCharProtocol,
    HidCharKeyboard,
    HidCharConsumer,
    HidCharMap,
    HidCharInfo,
    HidCharControl,
    HidCharCount,
};

static const BleGattCharacteristicParams ftv_hid_chars[HidCharCount] = {
    [HidCharProtocol] = FTV_CHAR(
        "Protocol Mode",
        0x2A4E,
        ftv_protocol_mode,
        1,
        CHAR_PROP_READ | CHAR_PROP_WRITE_WITHOUT_RESP,
        GATT_NOTIFY_ATTRIBUTE_WRITE,
        NULL),
    [HidCharKeyboard] = FTV_CHAR(
        "Keyboard",
        0x2A4D,
        ftv_zeros,
        FTV_KEYBOARD_REPORT_LEN,
        CHAR_PROP_READ | CHAR_PROP_NOTIFY,
        GATT_DONT_NOTIFY_EVENTS,
        &ftv_desc_keyboard),
    [HidCharConsumer] = FTV_CHAR(
        "Consumer",
        0x2A4D,
        ftv_zeros,
        FTV_CONSUMER_REPORT_LEN,
        CHAR_PROP_READ | CHAR_PROP_NOTIFY,
        GATT_DONT_NOTIFY_EVENTS,
        &ftv_desc_consumer),
    [HidCharMap] = FTV_CHAR(
        "Report Map",
        0x2A4B,
        ftv_report_map,
        sizeof(ftv_report_map),
        CHAR_PROP_READ,
        GATT_DONT_NOTIFY_EVENTS,
        NULL),
    [HidCharInfo] = FTV_CHAR(
        "HID Info",
        0x2A4A,
        ftv_hid_info,
        sizeof(ftv_hid_info),
        CHAR_PROP_READ,
        GATT_DONT_NOTIFY_EVENTS,
        NULL),
    [HidCharControl] = FTV_CHAR(
        "Control Point",
        0x2A4C,
        ftv_zeros,
        1,
        CHAR_PROP_WRITE_WITHOUT_RESP,
        GATT_NOTIFY_ATTRIBUTE_WRITE,
        NULL),
};

enum {
    InfoCharManufacturer,
    InfoCharPnp,
    InfoCharCount,
};

static const BleGattCharacteristicParams ftv_info_chars[InfoCharCount] = {
    [InfoCharManufacturer] = FTV_CHAR(
        "Manufacturer",
        0x2A29,
        ftv_manufacturer,
        sizeof(ftv_manufacturer) - 1,
        CHAR_PROP_READ,
        GATT_DONT_NOTIFY_EVENTS,
        NULL),
    [InfoCharPnp] = FTV_CHAR(
        "PnP ID",
        0x2A50,
        ftv_pnp_id,
        sizeof(ftv_pnp_id),
        CHAR_PROP_READ,
        GATT_DONT_NOTIFY_EVENTS,
        NULL),
};

static const BleGattCharacteristicParams ftv_battery_chars[1] = {
    FTV_CHAR(
        "Battery Level",
        0x2A19,
        ftv_battery_level,
        1,
        CHAR_PROP_READ | CHAR_PROP_NOTIFY,
        GATT_DONT_NOTIFY_EVENTS,
        NULL),
};

typedef struct {
    FuriHalBleProfileBase base;
    uint16_t info_svc;
    uint16_t battery_svc;
    uint16_t hid_svc;
    BleGattCharacteristicInstance info_chars[InfoCharCount];
    BleGattCharacteristicInstance battery_chars[1];
    BleGattCharacteristicInstance hid_chars[HidCharCount];
    GapSvcEventHandler* event_handler;
    FtvLinkCallback callback;
    void* context;
} FtvProfile;

static bool no_pin_ready = false;

bool ftv_profile_no_pin_ready(void) {
    return no_pin_ready;
}

/*
 * A Fire TV on its "remote not found" screen has no way to confirm a PIN, so we must report
 * "no input, no output" and get Just Works pairing. The firmware always reports a display and
 * does not export aci_gap_set_io_capability() to apps. Find it by its machine code instead of
 * a fixed address: it is only called when the surrounding code matches exactly.
 */
typedef uint8_t (*SetIoCapability)(uint8_t io_capability);

static SetIoCapability ftv_find_set_io_capability(void) {
    const uint32_t flash_start = 0x08000000;
    const uint32_t flash_end = 0x080A0000; /* stay in application code */
    const uint32_t opcode = 0x0085003F; /* OCF 0x085, OGF 0x3F as stored by the compiler */
    const uint32_t literal_offset = 0x44;
    /* push {r4,r5,r6,lr}; sub sp,#288; movs r5,#0; strb.w r0,[sp,#32]; movs r2,#24 */
    static const uint16_t prologue[] = {0xB570, 0xB0C8, 0x2500, 0xF88D, 0x0020, 0x2218};

    uint32_t found = 0;
    for(uint32_t addr = flash_start + literal_offset; addr < flash_end; addr += 4) {
        if(*(const volatile uint32_t*)addr != opcode) continue;
        uint32_t candidate = addr - literal_offset;
        if(memcmp((const void*)candidate, prologue, sizeof(prologue)) != 0) continue;
        if(found) return NULL; /* ambiguous: do not guess */
        found = candidate;
    }
    return found ? (SetIoCapability)(found | 1U) : NULL;
}

static BleEventAckStatus ftv_event_handler(void* event, void* context) {
    FtvProfile* profile = context;
    /* [0] packet type, [1] event code, [2] length, [3..] payload */
    const uint8_t* p = event;
    const uint8_t code = p[1];

    if(code == 0x05) { /* disconnection complete */
        FURI_LOG_I(TAG, "Disconnected, reason %02X", p[6]);
        profile->callback(FtvLinkSearching, 0, profile->context);
    } else if(code == 0x08) { /* encryption change */
        FURI_LOG_I(TAG, "Encryption status %02X enabled %u", p[3], p[6]);
        if(p[3] == 0 && p[6]) profile->callback(FtvLinkPaired, 0, profile->context);
    } else if(code == 0x3E && (p[3] == 0x01 || p[3] == 0x0A)) { /* LE connection complete */
        FURI_LOG_I(TAG, "Connection status %02X", p[4]);
        if(p[4] == 0) profile->callback(FtvLinkConnected, 0, profile->context);
    } else if(code == 0xFF) {
        const uint16_t ecode = p[3] | (p[4] << 8);
        if(ecode == 0x0407) { /* pairing complete */
            const uint8_t status = p[7];
            FURI_LOG_I(TAG, "Pairing status %02X reason %02X", status, p[8]);
            if(status == 0) {
                profile->callback(FtvLinkPaired, 0, profile->context);
            } else {
                profile->callback(FtvLinkConnected, status, profile->context);
            }
        } else if(ecode == 0x0402 || ecode == 0x0409) {
            FURI_LOG_W(TAG, "Host asked for a PIN (%04X)", ecode);
        }
    }
    /* Never consume the event: the firmware needs it as well */
    return BleEventNotAck;
}

static void ftv_service_start(
    uint16_t uuid16,
    uint8_t attributes,
    const BleGattCharacteristicParams* params,
    BleGattCharacteristicInstance* instances,
    size_t count,
    uint16_t* handle) {
    Service_UUID_t uuid = {.Service_UUID_16 = uuid16};
    furi_check(ble_gatt_service_add(UUID_TYPE_16, &uuid, PRIMARY_SERVICE, attributes, handle));
    for(size_t i = 0; i < count; i++) {
        ble_gatt_characteristic_init(*handle, &params[i], &instances[i]);
        ble_gatt_characteristic_update(*handle, &instances[i], NULL);
    }
}

static void
    ftv_service_stop(uint16_t handle, BleGattCharacteristicInstance* instances, size_t count) {
    for(size_t i = 0; i < count; i++) {
        ble_gatt_characteristic_delete(handle, &instances[i]);
    }
    ble_gatt_service_delete(handle);
}

static FuriHalBleProfileBase* ftv_profile_start(FuriHalBleProfileParams profile_params) {
    const FtvProfileParams* params = profile_params;
    furi_check(params && params->callback);

    FtvProfile* profile = malloc(sizeof(FtvProfile));
    profile->base.config = ftv_profile;
    profile->callback = params->callback;
    profile->context = params->context;

    SetIoCapability set_io_capability = ftv_find_set_io_capability();
    no_pin_ready = set_io_capability && (set_io_capability(IO_CAP_NO_INPUT_NO_OUTPUT) == 0);
    FURI_LOG_I(TAG, "No-PIN pairing: %s", no_pin_ready ? "on" : "UNAVAILABLE");

    profile->event_handler = ble_event_dispatcher_register_svc_handler(ftv_event_handler, profile);

    /* Attribute counts: 1 service + 2 per characteristic + CCCD + report reference */
    BleGattCharacteristicParams info_chars[InfoCharCount];
    memcpy(info_chars, ftv_info_chars, sizeof(info_chars));
    if(params->mode == FtvModeKeyboard) {
        info_chars[InfoCharManufacturer].data.fixed.ptr = (const uint8_t*)kbd_manufacturer;
        info_chars[InfoCharManufacturer].data.fixed.length = sizeof(kbd_manufacturer) - 1;
        info_chars[InfoCharPnp].data.fixed.ptr = kbd_pnp_id;
    }
    ftv_service_start(
        0x180A,
        1 + 2 * InfoCharCount,
        info_chars,
        profile->info_chars,
        InfoCharCount,
        &profile->info_svc);
    ftv_service_start(
        0x180F, 1 + 3, ftv_battery_chars, profile->battery_chars, 1, &profile->battery_svc);
    ftv_service_start(
        0x1812,
        1 + 2 * HidCharCount + 2 * 2,
        ftv_hid_chars,
        profile->hid_chars,
        HidCharCount,
        &profile->hid_svc);

    return &profile->base;
}

static void ftv_profile_stop(FuriHalBleProfileBase* base) {
    furi_check(base && base->config == ftv_profile);
    FtvProfile* profile = (FtvProfile*)base;

    ble_event_dispatcher_unregister_svc_handler(profile->event_handler);
    ftv_service_stop(profile->hid_svc, profile->hid_chars, HidCharCount);
    ftv_service_stop(profile->battery_svc, profile->battery_chars, 1);
    ftv_service_stop(profile->info_svc, profile->info_chars, InfoCharCount);
    free(profile);
}

static void ftv_profile_get_config(GapConfig* config, FuriHalBleProfileParams profile_params) {
    const FtvProfileParams* params = profile_params;
    const bool keyboard = params->mode == FtvModeKeyboard;
    memset(config, 0, sizeof(GapConfig));

    config->adv_service.UUID_Type = UUID_TYPE_16;
    config->adv_service.Service_UUID_16 = 0x1812;
    config->appearance_char = keyboard ? KBD_APPEARANCE : FTV_APPEARANCE;
    config->bonding_mode = true;
    config->pairing_method = GapPairingNone;
    config->conn_param.conn_int_min = 0x06; /* 7.5 ms */
    config->conn_param.conn_int_max = 0x24; /* 45 ms */

    if(!keyboard) {
        memcpy(config->mfg_data, ftv_mfg_data, sizeof(ftv_mfg_data));
        config->mfg_data_len = sizeof(ftv_mfg_data);
    }

    /* Own address, so bonds never clash with the phone app or stock BT remote */
    memcpy(config->mac_address, furi_hal_version_get_ble_mac(), sizeof(config->mac_address));
    config->mac_address[1] ^= keyboard ? 0xF2 : 0xF1; /* TVs cache names by address */
    config->mac_address[2] += 2;

    config->adv_name[0] = 0x09; /* AD type: complete local name */
    strlcpy(
        &config->adv_name[1], keyboard ? KBD_NAME : FTV_NAME, sizeof(config->adv_name) - 1);
}

static const FuriHalBleProfileTemplate ftv_profile_template = {
    .start = ftv_profile_start,
    .stop = ftv_profile_stop,
    .get_gap_config = ftv_profile_get_config,
};

const FuriHalBleProfileTemplate* const ftv_profile = &ftv_profile_template;

bool ftv_profile_send_keyboard(FuriHalBleProfileBase* base, uint8_t usage) {
    furi_check(base && base->config == ftv_profile);
    FtvProfile* profile = (FtvProfile*)base;
    const uint8_t report[FTV_KEYBOARD_REPORT_LEN] = {usage, 0, 0};
    /* The firmware helper returns true on FAILURE */
    return !ble_gatt_characteristic_update(
        profile->hid_svc, &profile->hid_chars[HidCharKeyboard], report);
}

bool ftv_profile_send_consumer(FuriHalBleProfileBase* base, uint16_t usage) {
    furi_check(base && base->config == ftv_profile);
    FtvProfile* profile = (FtvProfile*)base;
    const uint8_t report[FTV_CONSUMER_REPORT_LEN] = {usage & 0xFF, usage >> 8, 0, 0};
    return !ble_gatt_characteristic_update(
        profile->hid_svc, &profile->hid_chars[HidCharConsumer], report);
}
