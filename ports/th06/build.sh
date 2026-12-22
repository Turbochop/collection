#!/bin/bash
# build.sh - Touhou 6, kimchiman52's port: its release's package pinned by SHA-256 (ports/mvc2/fetch.sh).
#
#     ports/th06/build.sh WORKDIR
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=th06 REPO=kimchiman52/th06-mister
V=$(cat "$HERE/VERSION")
SHA=86f855d9eec9c1b5138bb31181b400635719e367cf2e441e675520093a6096e1      # th06-mister-0.1.0.tar.gz
. "$HERE/../mvc2/fetch.sh"
