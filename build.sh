#!/bin/sh
set -eu
cd "$(dirname "$0")"
out=${1:-../cp0-snow.deb}
cc=${CC:-aarch64-linux-gnu-gcc}
root=$(mktemp -d)
chmod 755 "$root"
trap 'rm -rf "$root"' EXIT
cp -r package/. "$root/"
dir=$root/usr/lib/cp0-snow
mkdir -p "$dir"
"$cc" -Wall -Wextra -O3 -fno-math-errno -fPIC -shared -s layer.c -o "$dir/snow.so" -pthread -lm
"$cc" -Wall -Wextra -O3 -fno-math-errno -s settings.c -o "$dir/settings" -lm
install -Dm644 snow.png "$root/usr/share/APPLaunch/share/images/cp0-snow.png"
mkdir -p "$root/usr/share/doc/cp0-snow"
cat LICENSE FONT-LICENSE > "$root/usr/share/doc/cp0-snow/copyright"
dpkg-deb --root-owner-group -Zxz --build "$root" "$out"
