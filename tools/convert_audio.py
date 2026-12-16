#!/usr/bin/env python3
"""Transcode the Shattered Pixel Dungeon audio assets to WAV for the HAL.

The Java game ships OGG music and MP3 sound effects. Both HAL backends decode
RIFF/WAVE only, so this tool converts every file to mono 16-bit 22050 Hz WAV
(the HAL's pull rate, src/hal/hal.h HAL_AUDIO_RATE) into a staging directory
that mirrors the Java relative layout:

    assets/audio/sounds/click.wav
    assets/audio/music/theme_1.wav
    assets/audio/manifest.json      <- the id -> file table

`manifest.json` is the id table the engine's sound bank is keyed by: a sound
id is the index of the path in Assets.Sounds.all (Assets.java, mirrored by
src/game/.../Assets.h and Sample::idFor), so the "sounds" array is in that
exact order. Music has no id: it is looked up by the original .ogg name.

The staged tree is git-ignored (assets/audio/.gitignore). Output is
deterministic: ffmpeg runs with bitexact flags, entries are emitted in a fixed
order and the manifest is only rewritten when its bytes change. Re-running is
cheap: an up-to-date WAV (newer than its source) is kept unless --force.

Usage
    python tools/convert_audio.py                 # convert everything
    python tools/convert_audio.py --check         # verify, non-zero on drift
    python tools/convert_audio.py --list          # print the id table only
    python tools/convert_audio.py --force         # reconvert everything
    python tools/convert_audio.py --src DIR --out DIR --ffmpeg PATH

ffmpeg is required for conversion: the default path on this machine, then
`ffmpeg` on PATH. Missing ffmpeg is a loud error, never a silent skip.

Exit codes: 0 ok, 1 drift / conversion failure, 2 bad arguments or no ffmpeg.
"""

from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import sys

# The Java original, read only (same default as tools/stage_assets.py).
DEFAULT_SRC = r"E:\整合\项目\spn\shattered-pixel-dungeon\core\src\main\assets"
DEFAULT_OUT = os.path.join("assets", "audio")
DEFAULT_FFMPEG = r"P:\Program Files\bin\ffmpeg.exe"

# HAL_AUDIO_RATE / the mono 16-bit PCM the backends decode. Pinned here so the
# manifest records what the files actually are.
SAMPLE_RATE = 22050
CHANNELS = 1
BITS = 16

# Assets.Sounds.all, in order: the sound id is the index here. Keep in sync
# with Assets.java (core) and the port's Assets.h / Assets.cpp. The stems are
# the Java file names under sounds/ (all .mp3 in SPD 4.0.3).
SOUND_ORDER = [
    "click", "badge", "gold",

    "door_open", "unlock", "item", "dewdrop", "step", "water", "grass",
    "trample", "sturdy",

    "hit", "miss", "hit_slash", "hit_stab", "hit_crush", "hit_magic",
    "hit_strong", "hit_parry", "hit_arrow", "atk_spiritbow", "atk_crossbow",
    "health_warn", "health_critical",

    "descend", "eat", "read", "lullaby", "drink", "shatter", "zap",
    "lightning", "levelup", "death", "challenge", "cursed", "trap", "evoke",
    "tomb", "alert", "meld", "boss", "blast", "plant", "ray", "beacon",
    "teleport", "charms", "mastery", "puff", "rocks", "burning", "falling",
    "ghost", "secret", "bones", "bee", "degrade", "mimic", "debuff",
    "chargeup", "gas", "chains", "scan", "sheep", "mine",
]

# The Java assets carry these extensions; a converted name swaps to .wav.
SOURCE_EXTS = (".ogg", ".mp3")


# ---------------------------------------------------------------------------
# pure mapping helpers (mirrored by audio_pump.h / audio_mix.h in C++)
# ---------------------------------------------------------------------------

def wav_rel(java_rel):
    """'sounds/click.mp3' -> 'sounds/click.wav'; None for other extensions."""
    stem, ext = os.path.splitext(java_rel)
    if ext.lower() not in SOURCE_EXTS:
        return None
    return stem + ".wav"


def sound_entries():
    """The id -> file table, id = index in Assets.Sounds.all."""
    return [
        {
            "id": i,
            "name": stem,
            "source": "sounds/%s.mp3" % stem,
            "wav": "sounds/%s.wav" % stem,
        }
        for i, stem in enumerate(SOUND_ORDER)
    ]


def music_entries(src):
    """Every music/*.ogg under the Java asset tree, sorted by name."""
    music_dir = os.path.join(src, "music")
    try:
        names = sorted(os.listdir(music_dir))
    except OSError:
        return []
    entries = []
    for name in names:
        full = os.path.join(music_dir, name)
        if not os.path.isfile(full):
            continue
        wav = wav_rel("music/" + name)
        if wav is None:
            continue
        entries.append({"source": "music/" + name, "wav": wav})
    return entries


def build_manifest(src):
    return {
        "version": 1,
        "sample_rate": SAMPLE_RATE,
        "channels": CHANNELS,
        "bits": BITS,
        "sounds": sound_entries(),
        "music": music_entries(src),
    }


def render_manifest(manifest):
    return json.dumps(manifest, indent=2, ensure_ascii=False) + "\n"


def host_path(root, rel):
    return os.path.join(root, *rel.split("/"))


# ---------------------------------------------------------------------------
# io / conversion
# ---------------------------------------------------------------------------

def write_if_changed(path, data):
    if os.path.exists(path):
        with open(path, "rb") as handle:
            if handle.read() == data:
                return False
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "wb") as handle:
        handle.write(data)
    return True


def find_ffmpeg(explicit):
    if explicit and os.path.isfile(explicit):
        return explicit
    found = shutil.which("ffmpeg")
    if found:
        return found
    return None


def convert_one(ffmpeg, src_file, dst_file):
    args = [
        ffmpeg, "-nostdin", "-hide_banner", "-loglevel", "error", "-y",
        "-i", src_file,
        "-map_metadata", "-1",
        "-ac", str(CHANNELS), "-ar", str(SAMPLE_RATE),
        "-sample_fmt", "s16", "-c:a", "pcm_s16le",
        "-fflags", "+bitexact", "-flags:a", "+bitexact",
        dst_file,
    ]
    proc = subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if proc.returncode != 0:
        message = proc.stderr.decode("utf-8", "replace").strip()
        raise RuntimeError("ffmpeg failed for %s: %s" % (src_file, message))


def up_to_date(src_file, dst_file):
    try:
        return (os.path.getsize(dst_file) > 0 and
                os.path.getmtime(dst_file) >= os.path.getmtime(src_file))
    except OSError:
        return False


def convert_all(ffmpeg, src, out, entries, force, quiet):
    converted = kept = 0
    failures = []
    for entry in entries:
        src_file = host_path(src, entry["source"])
        dst_file = host_path(out, entry["wav"])
        if not os.path.isfile(src_file):
            failures.append("missing source: %s" % entry["source"])
            continue
        if not force and up_to_date(src_file, dst_file):
            kept += 1
            continue
        os.makedirs(os.path.dirname(dst_file), exist_ok=True)
        try:
            convert_one(ffmpeg, src_file, dst_file)
        except RuntimeError as exc:
            failures.append(str(exc))
            continue
        converted += 1
    # Drop WAVs whose source no longer exists so staging and manifest agree.
    removed = 0
    expected = {host_path(out, e["wav"]) for e in entries}
    for root, _dirs, names in os.walk(out):
        for name in sorted(names):
            if not name.endswith(".wav"):
                continue
            full = os.path.join(root, name)
            if full not in expected:
                os.remove(full)
                removed += 1
    if not quiet:
        print("audio: %d file(s): %d converted, %d current, %d removed"
              % (len(entries), converted, kept, removed))
    return failures


def check(src, out, manifest_path, entries):
    problems = []
    expected_manifest = render_manifest(build_manifest(src))
    try:
        with open(manifest_path, "r", encoding="utf-8") as handle:
            actual = handle.read()
    except OSError as exc:
        actual = ""
        problems.append("manifest %s unreadable: %s" % (manifest_path, exc))
    if actual != expected_manifest:
        problems.append("manifest %s is out of date" % manifest_path)

    expected = {host_path(out, e["wav"]) for e in entries}
    for entry in entries:
        dst_file = host_path(out, entry["wav"])
        if not os.path.isfile(dst_file):
            problems.append("staged file missing: %s" % entry["wav"])
        elif os.path.getsize(dst_file) == 0:
            problems.append("staged file empty: %s" % entry["wav"])
    if os.path.isdir(out):
        for root, _dirs, names in os.walk(out):
            for name in sorted(names):
                if not name.endswith(".wav"):
                    continue
                full = os.path.join(root, name)
                if full not in expected:
                    problems.append("staged file not in manifest: %s"
                                    % os.path.relpath(full, out))

    if problems:
        for line in problems:
            print("DRIFT: %s" % line, file=sys.stderr)
        print("audio check FAILED (%d problem(s))" % len(problems),
              file=sys.stderr)
        return 1
    print("audio check passed: %d file(s) staged" % len(entries))
    return 0


def print_table(manifest):
    for entry in manifest["sounds"]:
        print("%3d  %-16s %s" % (entry["id"], entry["name"], entry["wav"]))
    for entry in manifest["music"]:
        print("  -  %-16s %s" % ("music", entry["wav"]))


# ---------------------------------------------------------------------------
# cli
# ---------------------------------------------------------------------------

def parse_args(argv):
    parser = argparse.ArgumentParser(
        description="Transcode SPD music/sounds to mono 16-bit 22050 Hz WAV.")
    parser.add_argument("--src", default=DEFAULT_SRC,
                        help="Java asset tree (read only)")
    parser.add_argument("--out", default=DEFAULT_OUT,
                        help="staging dir for the WAV files + manifest")
    parser.add_argument("--manifest", default=None,
                        help="id table path (default: <out>/manifest.json)")
    parser.add_argument("--ffmpeg", default=DEFAULT_FFMPEG,
                        help="ffmpeg executable")
    parser.add_argument("--check", action="store_true",
                        help="verify only; non-zero exit on drift")
    parser.add_argument("--list", action="store_true",
                        help="print the id -> file table and exit")
    parser.add_argument("--force", action="store_true",
                        help="reconvert even when the WAV is up to date")
    parser.add_argument("--quiet", action="store_true", help="no progress")
    return parser.parse_args(argv)


def main(argv):
    args = parse_args(argv)
    src = os.path.abspath(args.src)
    out = os.path.abspath(args.out)
    manifest_path = (os.path.abspath(args.manifest) if args.manifest
                     else os.path.join(out, "manifest.json"))

    manifest = build_manifest(src)
    if args.list:
        print_table(manifest)
        return 0

    if not os.path.isdir(src):
        print("error: asset source directory not found: %s" % src,
              file=sys.stderr)
        return 2

    entries = manifest["sounds"] + manifest["music"]

    if args.check:
        return check(src, out, manifest_path, entries)

    ffmpeg = find_ffmpeg(args.ffmpeg)
    if ffmpeg is None:
        print("error: ffmpeg not found (tried %s and PATH).\n"
              "       Install ffmpeg or pass --ffmpeg PATH."
              % args.ffmpeg, file=sys.stderr)
        return 2

    failures = convert_all(ffmpeg, src, out, entries, args.force, args.quiet)
    wrote = write_if_changed(manifest_path,
                             render_manifest(manifest).encode("utf-8"))
    if not args.quiet:
        print("%s %s" % ("wrote" if wrote else "unchanged", manifest_path))
    if failures:
        for line in failures:
            print("error: %s" % line, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
