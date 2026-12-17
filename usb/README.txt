SNOW 1.3.0  |  Cardputer Zero

Requires Debian arm64, APPLaunch 0.6.111 running as a user service,
320 x 170 RGB565 LCD, and root ADB over USB. Not for ESP32 or ADV.
The installer restarts APPLaunch. Return to the home carousel first.

1. Extract the entire ZIP and connect one Cardputer Zero via USB.
2. Install Android SDK Platform-Tools and make adb available on PATH.
   https://developer.android.com/tools/releases/platform-tools
   On Windows you can also put these files beside adb.exe and its DLLs.
3. On Windows open Install.cmd. On Linux/macOS run sh install.sh here.
4. Wait for "Snow installed" and open Snow in the carousel.

F/X or Up/Down select a row. Z/C or Left/Right change it.
Enter saves and closes. Esc cancels. R restores the Soft snow preset.
Language switches between English (default) and Ukrainian.
Autostart controls the next boot. Active now controls this boot.
Santa flies after a random pause in the selected range (5 to 600 seconds).
The timer pauses away from the home screen. Matching limits fix the interval.

Press D for Christmas decorations. Toggle gift, lid animation, fairy lights,
tree, snowman, candy battery and power wave independently. Enter saves.
Press P for a preview, then Esc to return. On the carousel a detected
power connection triggers the wave once. The low battery warning takes priority.

Press M to manage Snow. Disable effects saves the current choices and
turns off both Active now and Autostart. Re-enable both to restore them.
Uninstall Snow requires a second confirmation. Cancel is selected first.
Removal keeps ~/.cp0-snow and restarts APPLaunch. If passwordless sudo
is unavailable, use Remove.cmd or sh remove.sh over USB instead.
If the launcher cannot start, run adb shell dpkg -r cp0-snow and reboot.

The USB installer activates a per-user module which loads a shared library in the APPLaunch user service with
LD_PRELOAD. The original launcher binary is unchanged. Custom themes and
other display modules may interfere. Tested via Linux on a modified
APPLaunch 0.6.111 build. Windows, macOS and stock firmware are unverified.
