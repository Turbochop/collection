# fetch.sh - sourced by ports/mvc2/build.sh and ports/cvs2/build.sh (W, NAME, REPO, V, SHA set): the
# address and the SHA-256 pinned in build.sh checked against his release on GitHub (its API names each
# file's SHA-256 and size: nothing is downloaded, so his downloads count only players' installs), then
# only those go into the package (source.txt: "URL SHA256 SIZE"). Pinedra Collection downloads it from
# his GitHub when a player installs the game
PKG=$NAME-mister-$V.tar.gz
URL=https://github.com/$REPO/releases/download/$V/$PKG
O=$W/$NAME-mister
rm -rf "$O"
mkdir -p "$O"
read -r DIGEST SIZE < <(curl -fsSL "https://api.github.com/repos/$REPO/releases/tags/$V" | python3 -c '
import json, sys
for a in json.load(sys.stdin)["assets"]:
    if a["name"] == sys.argv[1]:
        print(a.get("digest") or "none", a["size"])' "$PKG")
[ "$DIGEST" = "sha256:$SHA" ] || { echo "$PKG: GitHub names ${DIGEST:-no file}, not the SHA-256 this build pins"; exit 1; }
echo "$URL $SHA $SIZE" > "$O/source.txt"
cp "$HERE/VERSION" "$O/VERSION"
cat "$O/source.txt"
