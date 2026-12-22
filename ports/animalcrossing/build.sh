#!/bin/bash
# build.sh - Animal Crossing, kimchiman52's port: its release's package pinned by SHA-256 (ports/mvc2/fetch.sh).
#
#     ports/animalcrossing/build.sh WORKDIR
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$1"
W=$(cd "$1" && pwd)
NAME=animalcrossing REPO=kimchiman52/animal-crossing-mister
V=$(cat "$HERE/VERSION")
SHA=7e390bd56066ea598e902d3b2b3e04b11143a30d4b17a89580b1294a49675fa7      # animalcrossing-mister-0.1.0.tar.gz
. "$HERE/../mvc2/fetch.sh"
