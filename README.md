# Fire TV Remote for Flipper Zero

Use a Flipper Zero as a Bluetooth remote for an Amazon Fire TV Stick, even if you
have lost the original remote. No Wi-Fi, phone or OTG cable is needed.

![The searching, main, media and options screens](docs/images/overview.png)

- Pairs from the Fire TV's "remote not found" screen, with no PIN
- Upright layout, held like a normal remote, with a large round pad
- Power, navigation, Back, Home, play/pause, rewind, fast forward, volume, mute and Menu
- Hold a direction to keep scrolling
- Remembers the pairing, separately from the Flipper mobile app
- Optional keyboard mode (experimental)

## Compatibility

| | Status |
|---|---|
| Fire TV Stick, model S3L46N | Works |
| Other Fire TV devices | Not tested |
| Momentum firmware `mntm-dev` build `d3f89dfe` (API 87.1) | Works |
| Other Flipper firmware | Not tested; you will need to [build it yourself](docs/DEVELOPMENT.md) |

Tried another combination? Please open an issue and say how it went.

## Install

**Prebuilt app**, only for the Momentum build listed above:

1. Download [`prebuilt/firetv_remote.fap`](prebuilt/firetv_remote.fap).
2. Copy it to `SD Card/apps/Bluetooth/` with qFlipper or the Flipper mobile app.
3. On the Flipper, open **Apps → Bluetooth → Fire TV Remote**.

**Any other firmware:** follow the [build instructions](docs/DEVELOPMENT.md).

## Quick start

1. Open the app. It says **Searching** and is already in pairing mode.
2. Hold the Flipper close to the Fire TV Stick.
3. Unplug the Stick's power, plug it back in and wait for the "remote not found" screen.
4. Wait a minute or two for **Connected**.

## Controls

Hold the Flipper upright: screen at the top, buttons at the bottom.

<img src="docs/images/how-to-hold.png" alt="Drawing of the Flipper held upright, with the Back button at the bottom left" width="420">

| Button | Main screen | Media screen |
|---|---|---|
| Up / Down | Move | Volume up / down |
| Left / Right | Move | Rewind / fast forward |
| OK | Select | Play / pause |
| Hold OK | Open the media screen | Mute |
| Back | Back | Return to the main screen |
| Hold Back | Home | Options |
| Keep holding Back (about 2 seconds) | Power | |

To close the app: hold OK, hold Back, then choose **Exit app**.

The [user guide](docs/USER_GUIDE.md) shows every button with a
screenshot, and covers options, unpairing and troubleshooting.

## Documentation

- [User guide](docs/USER_GUIDE.md)
- [Building and technical notes](docs/DEVELOPMENT.md)

## Responsible use

Only pair with devices you own or have permission to use.

This is an unofficial project. It is not affiliated with or endorsed by Amazon or
Flipper Devices. Fire TV and Alexa are trademarks of Amazon.com, Inc. or its affiliates.

## Credits

The remote's identity and button codes come from public research by:

- [nasmcdermott/linux-firetv-remote](https://github.com/nasmcdermott/linux-firetv-remote)
- [sabaatworld/ha-bt-remote-voice](https://github.com/sabaatworld/ha-bt-remote-voice)
- [hkfuertes/ha-bluetooth-tv-remotes](https://github.com/hkfuertes/ha-bluetooth-tv-remotes)

Built for [Momentum Firmware](https://github.com/Next-Flip/Momentum-Firmware).
Developed with help from Claude Code.

## License

[MIT](LICENSE)
