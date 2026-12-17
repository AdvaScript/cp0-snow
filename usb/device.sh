#!/bin/sh
set -eu
die(){ echo "$1" >&2; exit 1; }
[ "$(id -u)" = 0 ] || die "Root ADB shell required."
pid=$(pidof M5CardputerZero-APPLaunch || true)
case "$pid" in ''|*[!0-9]*) die "Open the stock launcher first.";; esac
uid=$(stat -c %u "/proc/$pid")
user=$(id -nu "$uid")
ctl(){ runuser -u "$user" -- env XDG_RUNTIME_DIR="/run/user/$uid" systemctl --user "$@"; }
[ "$(ctl show APPLaunch -p MainPID --value)" = "$pid" ] || die "Unexpected launcher service."
module(){ runuser -u "$user" -- env XDG_RUNTIME_DIR="/run/user/$uid" /usr/lib/cp0-snow/settings "$1"; }
restart(){ ctl daemon-reload && ctl restart APPLaunch; }
case "$1" in
remove)
 module --unlink || true
 dpkg -r cp0-snow
 restart
 echo "Snow removed. Preferences kept."
 exit 0;;
install) ;;
*) exit 2;;
esac
[ "$(dpkg --print-architecture)" = arm64 ] || die "Requires arm64."
[ "$(dpkg-query -W -f='${Version}' applaunch)" = 0.6.111 ] || die "Requires APPLaunch 0.6.111."
[ -c /dev/fb_lcd ] && [ "$(cat /sys/class/graphics/fb0/virtual_size)" = 320,170 ] && [ "$(cat /sys/class/graphics/fb0/bits_per_pixel)" = 16 ] || die "Unsupported LCD."
case "$(ctl show APPLaunch -p Environment --value)" in
 *LD_PRELOAD=/usr/lib/cp0-snow/snow.so*) ;;
 *LD_PRELOAD=*) die "Existing launcher preload detected.";;
esac
cd "$2"
dpkg-deb -x snow.deb check
for file in check/usr/lib/cp0-snow/settings check/usr/lib/cp0-snow/snow.so; do
 result=$(ldd -r "$file" 2>&1) || die "$result"
 case "$result" in *"not found"*|*"undefined symbol"*) die "$result";; esac
done
dpkg -i snow.deb
ctl daemon-reload
if module --enable && restart; then
 sleep 6
 pid=$(ctl show APPLaunch -p MainPID --value)
 if [ "$pid" -gt 0 ] && grep -qsx snow-render /proc/"$pid"/task/*/comm && [ "$(ctl show APPLaunch -p NRestarts --value)" = 0 ]; then
  echo "Snow installed. Open Snow in the carousel."
  exit 0
 fi
fi
echo "Launcher check failed. Removing Snow."
module --unlink || true
dpkg -r cp0-snow
restart
exit 1
