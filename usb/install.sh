#!/bin/sh
set -eu
cd "$(dirname "$0")"
adb=${ADB:-adb}
if [ -x ./adb ]; then adb=./adb; fi
dir=$("$adb" shell -T mktemp -d /tmp/cp0snow.XXXXXXXX)
case "$dir" in /tmp/cp0snow.????????) ;; *) exit 1;; esac
trap '"$adb" shell -T "rm -rf -- $dir"' EXIT
"$adb" push snow.deb "$dir/"
"$adb" shell -T sh -s -- install "$dir" <device.sh
