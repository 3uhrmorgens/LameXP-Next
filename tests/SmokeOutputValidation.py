#!/usr/bin/env python3
"""Negative and positive FFprobe integration checks for staged output files."""
import argparse
import json
import shutil
import subprocess
import tempfile
from pathlib import Path


def check(ffprobe, path):
    p = subprocess.run([ffprobe, "-v", "error",
                        "-show_entries", "stream=codec_type,codec_name,channels,sample_rate",
                        "-of", "json", str(path)],
                       capture_output=True, text=True, timeout=20, check=False)
    if p.returncode != 0:
        return False
    try:
        streams = json.loads(p.stdout)["streams"]
    except (ValueError, KeyError, TypeError):
        return False
    return any(stream.get("codec_type") == "audio" and
               stream.get("codec_name") == "mp3" and
               stream.get("channels") == 2 and
               stream.get("sample_rate") == "44100"
               for stream in streams)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--ffmpeg", default=shutil.which("ffmpeg"))
    parser.add_argument("--ffprobe", default=shutil.which("ffprobe"))
    opts = parser.parse_args()
    if not opts.ffmpeg or not opts.ffprobe:
        raise SystemExit("FFmpeg and FFprobe required")
    with tempfile.TemporaryDirectory(prefix="lamexp-validation-") as temp:
        root = Path(temp)
        good = root / "good.mp3"
        result = subprocess.run([opts.ffmpeg, "-hide_banner", "-loglevel", "error",
                                 "-f", "lavfi", "-i", "sine=frequency=440:duration=2",
                                 "-ar", "44100", "-ac", "2", "-c:a", "libmp3lame",
                                 "-y", str(good)],
                                capture_output=True, text=True, timeout=45, check=False)
        assert result.returncode == 0, result.stderr
        assert check(opts.ffprobe, good), "Valid MP3 should pass audio probe"
        corrupt = root / "corrupt.mp3"
        corrupt.write_bytes(b"not a media file\x00" * 20)
        assert not check(opts.ffprobe, corrupt), "Corrupt file must fail"
        empty = root / "empty.mp3"
        empty.write_bytes(b"")
        assert not check(opts.ffprobe, empty), "Empty file must fail"
        wav = root / "wrong-codec.wav"
        r = subprocess.run([opts.ffmpeg, "-hide_banner", "-loglevel", "error",
                            "-i", str(good), "-c:a", "pcm_s16le", "-y", str(wav)],
                           capture_output=True, text=True, timeout=45, check=False)
        assert r.returncode == 0, r.stderr
        assert not check(opts.ffprobe, wav), "Wrong codec must fail"
        print("PASS: valid audio accepted, corrupt/empty/wrong codec rejected")


if __name__ == "__main__":
    main()
