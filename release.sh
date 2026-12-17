#!/bin/sh
set -eu
cd "$(dirname "$0")"
version=$(awk '/^Version:/{print $2}' package/DEBIAN/control)
deb="cp0-snow_${version}_arm64.deb"
zip="Snow-${version}-USB.zip"
mkdir -p build
sh build.sh "build/$deb"
test "$(dpkg-deb -f "build/$deb" Architecture)" = arm64
test "$(dpkg-deb -f "build/$deb" Version)" = "$version"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cp -r usb "$tmp/Snow"
cp "build/$deb" "$tmp/Snow/snow.deb"
(cd "$tmp" && zip -q -r "$zip" Snow)
cp "$tmp/$zip" build/
(cd build && sha256sum "$deb" "$zip" > SHA256SUMS)
