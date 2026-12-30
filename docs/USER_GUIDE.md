# User guide

## How to hold it

<img src="images/how-to-hold.png" alt="Drawing of the Flipper held upright, with the screen at the top, arrows and OK below it, and the Back button at the bottom left" width="480">

Turn the Flipper so that the screen is at the top and the buttons are at the bottom. The
arrows then match what you see on the TV.

## Pairing for the first time

1. On the Flipper, open **Apps → Bluetooth → Fire TV Remote**. The app starts in pairing
   mode and shows **Searching**.
2. Hold the Flipper within a metre or so of the Fire TV Stick.
3. Unplug the Stick's power and plug it back in.
4. Wait for the screen saying the remote can't be found.
5. Give it a minute or two. The Flipper changes to **Connecting**, then **Connected**, and
   its blue light turns on.

| 1. Searching | 2. Connecting | 3. Connected |
|:---:|:---:|:---:|
| <img src="images/searching.png" alt="searching screen" width="120"> | <img src="images/connecting.png" alt="connecting screen" width="120"> | <img src="images/main.png" alt="main screen" width="120"> |

Next time, just open the app. It reconnects to the same Stick by itself.

## Main screen

The button you press lights up. Hold an arrow to keep moving.

| Up | Down | Left | Right |
|:---:|:---:|:---:|:---:|
| <img src="images/main-up.png" alt="main up screen" width="120"> | <img src="images/main-down.png" alt="main down screen" width="120"> | <img src="images/main-left.png" alt="main left screen" width="120"> | <img src="images/main-right.png" alt="main right screen" width="120"> |
| Move up | Move down | Move left | Move right |

| OK | Back | Hold Back | Keep holding Back |
|:---:|:---:|:---:|:---:|
| <img src="images/main-ok.png" alt="main ok screen" width="120"> | <img src="images/main-back.png" alt="main back screen" width="120"> | <img src="images/main-home.png" alt="main home screen" width="120"> | <img src="images/main-power.png" alt="main power screen" width="120"> |
| Select | Go back | Home | Power |

- **Home:** hold Back until the house lights up, then let go.
- **Power:** keep holding Back, for about 2 seconds in total, until the screen says **Power**.
- **Media screen:** hold OK.

## Media screen

Hold OK on the main screen to get here.

| Up | Down | Left | Right |
|:---:|:---:|:---:|:---:|
| <img src="images/media-up.png" alt="media up screen" width="120"> | <img src="images/media-down.png" alt="media down screen" width="120"> | <img src="images/media-left.png" alt="media left screen" width="120"> | <img src="images/media-right.png" alt="media right screen" width="120"> |
| Volume up | Volume down | Rewind | Fast forward |

| OK | Back | Hold Back |
|:---:|:---:|:---:|
| <img src="images/media-ok.png" alt="media ok screen" width="120"> | <img src="images/media-back.png" alt="media back screen" width="120"> | <img src="images/options.png" alt="options screen" width="120"> |
| Play / pause | Return to the main screen | Open Options |

- **Mute:** hold OK.

Volume, mute and power depend on how the Stick controls your TV or soundbar, so they may
not work on every setup.

## Options

From the media screen, hold Back. Use Up and Down to choose, OK to select, and Back to leave.

| Options | Confirmation |
|:---:|:---:|
| <img src="images/options.png" alt="options screen" width="120"> | <img src="images/options-confirm.png" alt="options confirm screen" width="120"> |

| Option | What it does |
|---|---|
| Power | Presses the power button |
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
| Volume, mute or power does nothing | On the Fire TV, open **Settings → Equipment Control** and check that your TV or soundbar is set up. Menu names vary by model |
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
