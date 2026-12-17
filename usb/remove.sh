#!/bin/sh
set -eu
cd "$(dirname "$0")"
adb=${ADB:-adb}
if [ -x ./adb ]; then adb=./adb; fi
"$adb" shell -T sh -s -- remove <device.sh
