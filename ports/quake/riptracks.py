#!/usr/bin/env python3
# riptracks.py CUE OUTDIR - the audio tracks of a CD image (raw 2352-byte sectors, as GOG ships
# Quake's CDs: game.gog and game.cue) as OUTDIR/trackNN.ogg, Ogg Vorbis at quality 4 through
# ffmpeg. A track runs from its INDEX 01 to the next track's INDEX 00 (or 01), the last to the end.
import os, re, subprocess, sys
cue, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
img = os.path.join(os.path.dirname(cue), re.search(r'FILE "([^"]+)"', open(cue).read()).group(1))
tracks, cur = [], None
for line in open(cue):
    w = line.split()
    if w[:1] == ["TRACK"]:
        cur = {"n": int(w[1]), "audio": w[2] == "AUDIO"}
        tracks.append(cur)
    elif w[:1] == ["INDEX"]:
        m, s, f = map(int, w[2].split(":"))
        cur["i" + w[1][-1]] = ((m * 60 + s) * 75 + f) * 2352
size = os.path.getsize(img)
with open(img, "rb") as fh:
    for k, t in enumerate(tracks):
        if not t["audio"]:
            continue
        nxt = tracks[k + 1] if k + 1 < len(tracks) else None
        end = (nxt.get("i0", nxt["i1"]) if nxt else size)
        fh.seek(t["i1"])
        pcm = fh.read(end - t["i1"])
        dst = os.path.join(out, "track%02d.ogg" % t["n"])
        subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-f", "s16le", "-ar", "44100", "-ac", "2", "-i", "-",
                        "-c:a", "libvorbis", "-q:a", "4", dst], input=pcm, check=True)
        print("%s %5.1f s" % (dst, len(pcm) / 176400))
