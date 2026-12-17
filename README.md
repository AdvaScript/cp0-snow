# Snow for Cardputer Zero

<img src="screenshots/gift.png" width="640" alt="Snow with a gift, holiday lights and a candy-striped battery on a Cardputer Zero">

[Download the USB installer](https://github.com/AdvaScript/cp0-snow/releases/download/v1.3.0/Snow-1.3.0-USB.zip) · [All releases](https://github.com/AdvaScript/cp0-snow/releases)

Snow falls across the home carousel and drifts in the opposite direction when you scroll. A pixel-art sleigh with three reindeer crosses the top of the screen between the clock and the icons.

![Snow settings](screenshots/settings.png) ![Christmas decor](screenshots/decor.png)

## Christmas Update

Press **D** in Snow for seven independent switches. Change a switch with Z/C and save with Enter. Store becomes a wrapped gift. The lid lifts on selection and when you hold Enter. The original artwork stays on disk. Lights shimmer along the top, a tree twinkles on the left and a snowman occasionally peeks in from the right.

![Charging preview](screenshots/power.png)

Press **P** to preview the wave and **Esc** to return. The renderer checks the BQ27220 battery status and USB device state. A new power connection sends a blue pulse from the right edge for 2.1 seconds. The pulse can wait up to 30 seconds for the carousel if you leave the home screen. It does not wake the device. On a connected USB host the stripes slow down at 100%. The standard low-battery indicator takes priority below 3%. A power-only cable may not register at full charge when the gauge reports no charging and there is no USB data connection.

## Compatibility

Snow 1.3.0 targets **M5Stack Cardputer Zero, Debian arm64, APPLaunch 0.6.111** and the standard 320 × 170 RGB565 layout. The USB installer checks the launcher version before installation. ESP32 Cardputer and ADV devices are unsupported.

Activation adds a user-service drop-in that sets LD_PRELOAD for APPLaunch. It leaves the launcher executable intact. The module intercepts the LCD mapping and full-frame writes, keeps a clean frame and uses a separate rendering thread. It identifies the home carousel from the slider and arrow. Other layouts, display extensions and preload settings may conflict. Effects pause when you leave the carousel or lock the device.

## Install

Download the USB ZIP from [Releases](https://github.com/AdvaScript/cp0-snow/releases), extract it, and connect one device with root ADB enabled. Return to the carousel. Put [ADB](https://developer.android.com/tools/releases/platform-tools) on your PATH.

- **Windows** — run `Install.cmd`.
- **Linux or macOS** — run `sh install.sh` from the extracted Snow folder.

The installer restarts APPLaunch. Open **Snow** on the carousel. If installing a local Debian package on the device, run `sudo apt install ./cp0-snow_1.3.0_arm64.deb` and open Snow.

**Store and standalone DEB installation** — Open Snow and press Enter on the Enable Snow screen. Esc cancels. Activation creates only `~/.config/systemd/user/APPLaunch.service.d/cp0-snow.conf` for your account and restarts APPLaunch. The USB installer performs this step for you. Direct removal via a package manager may leave an inactive reference to the optional environment file. Reboot after direct removal.

![Activation](screenshots/enable.png)

## Controls

| Key | Action |
| --- | --- |
| F / X or up / down | Select a row |
| Z / C or left / right | Change the value |
| Enter | Save and return to the launcher |
| Esc | Discard edits or back out of a dialog |
| R | Restore the Soft snow preset |
| D | Enter or leave Christmas decor |
| P | Show or replay the effects preview |
| M | Open Manage Snow |

English is the default. Ukrainian is available in the first row. Both fonts are embedded. Upgrades preserve the selected language.

**Autostart** sets the state at the next system boot. **Active now** controls the current boot. Santa waits 45–120 seconds by default. Set both limits to the same value for a fixed pause. Choose any interval from 5 to 600 seconds in five-second steps.

The four presets change snowfall without resetting the language or the Santa timer settings. Tune the size, opacity, tint, shape, wind, sway, depth and scroll response. Higher frame rates use more power.

## Disable or uninstall

![Manage Snow](screenshots/manage.png) ![Removal confirmation](screenshots/confirm.png)

Press **M**. **Disable effects** saves your edits and switches off both Active now and Autostart. **Uninstall Snow** asks for a second confirmation with Cancel selected. It removes only the cp0-snow package and restarts the launcher. Preferences remain in `~/.cp0-snow`.

In-app removal calls `sudo -n /usr/bin/dpkg --remove cp0-snow`. It relies on existing permissions and does not install a sudo rule. If your image does not allow this, use `Remove.cmd` or `sh remove.sh` from the USB bundle. If the launcher cannot start, run `adb shell dpkg -r cp0-snow` from the host and reboot the device.

## Build

On a Debian or Ubuntu development machine run

```sh
sudo apt install gcc-aarch64-linux-gnu libc6-dev-arm64-cross dpkg-dev zip
sh release.sh
```

On arm64 Debian use `CC=gcc sh release.sh`. The build writes the Debian package, USB ZIP and SHA-256 checksums to `build/`. Generated assets are included. To regenerate them, install Pillow, fontconfig and DejaVu Sans Bold and run `python3 assets.py`.

See [publication notes](PUBLISHING.md) and [release history](CHANGELOG.md). The application code and original sprites use the [MIT license](LICENSE). Embedded DejaVu glyphs retain their [font license](FONT-LICENSE).
