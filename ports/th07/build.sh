#!/bin/bash
# build.sh - Touhou 7, kimchiman52's port: its release's package pinned by SHA-256 (ports/mvc2/fetch.sh).
#
#     ports/th07/build.sh WORKDIR
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=th07 REPO=kimchiman52/th07-mister
V=$(cat "$HERE/VERSION")
SHA=52e7b2623c19384f4a843270af1933e8580b0b13da3dee4cc1c9a714a18565c8      # th07-mister-0.1.0.tar.gz
. "$HERE/../mvc2/fetch.sh"
