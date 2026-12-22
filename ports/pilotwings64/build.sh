#!/bin/bash
# Only the scripts and release pin go in Collection. The matching build needs a US cartridge.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
O=$W/pilotwings64-mister
V=$(cat "$HERE/VERSION")
PKG=pilotwings64-mister-$V.tar.gz
URL=https://github.com/Turbochop/pilotwings64-pinedra/releases/download/v$V/$PKG
SHA=6f1b0d6188ee712ac2cb97778f10143bb8496a859c16ed9c681391cd9d4c3b00
if [ ! -f "$W/$PKG" ]; then
    curl -fsSL --retry 2 -m 300 -o "$W/$PKG.part" "$URL"
    echo "$SHA  $W/$PKG.part" | sha256sum -c --quiet
    mv "$W/$PKG.part" "$W/$PKG"
fi
echo "$SHA  $W/$PKG" | sha256sum -c --quiet
mkdir -p "$O"
install -m 755 "$HERE/run.sh" "$HERE/prepare.sh" "$O/"
cp "$HERE/VERSION" "$O/"
echo "$URL $SHA $(wc -c < "$W/$PKG") unpack" > "$O/source.txt"
cat "$O/source.txt"
