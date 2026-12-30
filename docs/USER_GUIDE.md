# User guide

## Pairing for the first time

1. On the Flipper, open **Apps → Bluetooth → Fire TV Remote**. The app starts in
   pairing mode and shows **Searching**.
2. Hold the Flipper within a metre or so of the Fire TV Stick.
3. Unplug the Stick's power and plug it back in.
4. Wait for the screen saying the remote can't be found.
5. Give it a minute or two. The Flipper changes to **Connecting**, then **Connected**,
   and its blue light turns on.

Next time, just open the app. It reconnects to the same Stick by itself.

## Screens

### Main screen

The round pad moves around the Fire TV, and OK selects.

- **Back:** go back
- **Hold Back:** Home
- **Hold OK:** open the media screen

### Media screen

- **Up / Down:** volume
- **Left / Right:** rewind and fast forward
- **OK:** play or pause
- **Hold OK:** mute
- **Back:** return to the main screen
- **Hold Back:** open Options

Volume and mute depend on how the Stick controls your TV or soundbar, so they may not
work on every setup.

### Options

| Option | What it does |
|---|---|
| Menu key | Presses the Fire TV Menu (three lines) button |
| Pair again | **Erases the pairing** and starts again |
| Keyboard / TV remote | Switches mode. **This also erases the pairing** |
| Exit app | Closes the app and restores the Flipper's normal Bluetooth |

Options that erase the pairing ask **Sure?** first. Press OK to go ahead or Back to cancel.

## Keyboard mode (experimental)

In this mode the Flipper appears as a normal Bluetooth keyboard named **Flipper Remote**.
It is meant for a Fire TV that ignores the normal remote mode. It has not been tested on
a real device yet.

You need another way to move around the Fire TV menus first, such as the TV's own remote
over HDMI-CEC or Amazon's Fire TV phone app.

1. On the Flipper, open Options and choose **Keyboard**.
2. On the Fire TV, open **Settings → Controllers & Bluetooth Devices →
   Other Bluetooth Devices → Add Bluetooth Devices**.
3. Choose **Flipper Remote**.

## Troubleshooting

| Problem | Try this |
|---|---|
| Stays on **Searching** | Restart the Stick with the Flipper close by and wait on the "remote not found" screen. It may not work first time. Then try **Pair again** and restart the Stick |
| **Failed (XX)** | Choose **Pair again** and restart the Stick. If it keeps happening, open an issue with the code |
| **PIN mode** | The app could not turn on no-PIN pairing on this firmware. See [technical notes](DEVELOPMENT.md#no-pin-pairing) |
| The app won't open, or shows an API or version error | The app was built for different firmware. [Build it](DEVELOPMENT.md) for yours |
| Arrows go the wrong way | Hold the Flipper upright, with the screen above the buttons |
| Stopped working after a firmware update | Rebuild the app for the new firmware |

## Removing the Flipper

On the Fire TV, open **Settings → Controllers & Bluetooth Devices** and remove the
Flipper, which is probably listed as **AR**. Make sure you have another way to control
the Fire TV first.

To erase the pairing on the Flipper, delete `SD Card/apps_data/firetv_remote/`.

## Privacy

The app uses only Bluetooth. Pairing keys are stored on the Flipper's SD card in
`apps_data/firetv_remote/firetv.keys`. Don't share that file.
