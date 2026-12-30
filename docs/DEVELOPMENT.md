# Building and technical notes

## Build

You need Python 3 and [uFBT](https://pypi.org/project/ufbt/). The SDK must match the
firmware on your Flipper.

```sh
python -m pip install --upgrade ufbt
git clone https://github.com/VishwaksenaMaganti/Firetv_Remote_Flipper.git
cd Firetv_Remote_Flipper
```

Choose the SDK for Momentum's development channel:

```sh
ufbt update --index-url=https://up.momentum-fw.dev/firmware/directory.json --channel=dev
```

For Momentum's release channel, use `--channel=release`. For official firmware, run
`ufbt update` with no options. Neither has been tested with this app.

Build the app, or build and start it on a connected Flipper:

```sh
ufbt
ufbt launch
```

The result is `dist/firetv_remote.fap`. To install it, copy it to `SD Card/apps/Bluetooth/`.

## Source files

| File | Contents |
|---|---|
| `firetv_remote.c` | App startup and shutdown, button handling, pairing options |
| `ftv_ui.c`, `ftv_ui.h` | Drawing for all screens |
| `ftv_profile.c`, `ftv_profile.h` | Bluetooth identity, services, pairing and key reports |

## How it works

The app replaces the Flipper's Bluetooth profile with a HID-over-GATT remote, and
restores the default profile when it closes. In remote mode it uses the public identity
of an Alexa Voice Remote:

| Field | Value |
|---|---|
| Name | `AR` |
| Appearance | `0x0180` (generic remote control) |
| Vendor / product | `0x0171` / `0x0414` |
| Advertised service | `0x1812` (HID) |

The report map contains the real remote's keyboard and consumer-control sections.
Voice is not supported.

### Button codes

| Button | HID page | Usage |
|---|---|---|
| Up, Down, Left, Right | Keyboard | `0x52`, `0x51`, `0x50`, `0x4F` |
| Select | Keyboard | `0x58` (`0x28` in keyboard mode) |
| Back | Keyboard | `0xF1` |
| Home | Consumer | `0x0223` |
| Power | Consumer | `0x0030` |
| Menu | Consumer | `0x0040` |
| Play/pause, rewind, fast forward | Consumer | `0x00CD`, `0x00B4`, `0x00B3` |
| Volume up, volume down, mute | Consumer | `0x00E9`, `0x00EA`, `0x00E2` |

### No-PIN pairing

The "remote not found" screen gives you no way to confirm a PIN, so the Flipper has to
report that it has no input and no output. The firmware function for this,
`aci_gap_set_io_capability()`, is not exported to apps.

The app searches the firmware's code for that function and calls it only if it finds
exactly one match for a known byte pattern. This was confirmed on Momentum
`d3f89dfe`. If there is no match, the app does not call anything and shows **PIN mode**.
In that case `ftv_find_set_io_capability()` in `ftv_profile.c` needs a new pattern for
your firmware. Exporting the function in the firmware would be the cleaner fix.

The stock battery and device-information services require authenticated reads, which
would also force a PIN, so the app provides its own.

### Advertising

The firmware slows advertising after 60 seconds. The app restarts it every 50 seconds
while searching so that the Fire TV can find it quickly.

## Debugging

With the app open, connect the Flipper by USB, open its serial command line and run:

```
log info
```

Lines tagged `FireTvRemote` show connections, encryption and pairing results.

## Contributing

Issues and pull requests are welcome. For device reports, include the Fire TV model,
Flipper firmware version and what the app showed.
