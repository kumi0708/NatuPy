"""Bake the Web viewer clips for UE, or check the committed binary data."""
import argparse
import json
import struct
from pathlib import Path

BASE = Path(__file__).resolve().parent
SOURCE = BASE.parent / "examples/viewer/clips"
TARGET = BASE / "Content/Motion"


def encode(path):
    clip = json.loads(path.read_text(encoding="utf-8"))
    frames, poses = clip["frames"], clip["poses"]
    if (clip["tip"] != 14 or len(clip["rest"]) != 38 or len(frames) < 2
            or len(frames) != len(poses)):
        raise ValueError(f"Invalid motion layout in {path}")
    buf = bytearray()
    for point in clip["rest"]:
        buf.extend(struct.pack("<3d", *point))
    for i, (frame, pose) in enumerate(zip(frames, poses)):
        if len(frame) != 114 or len(pose) != 3:
            raise ValueError(f"Invalid sample {i} in {path}")
        buf.extend(struct.pack("<118d", i / 60, *frame, *pose))
    return buf


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Compare without writing files")
    args = parser.parse_args()
    clips = sorted(SOURCE.glob("*.json"))
    if len(clips) != 108:
        raise SystemExit(f"Expected 108 motion clips, found {len(clips)}")
    if not args.check:
        TARGET.mkdir(exist_ok=True, parents=True)
    for path in clips:
        out = TARGET / (path.stem + ".bin")
        expected = encode(path)
        if not out.exists() or out.read_bytes() != expected:
            if args.check:
                raise SystemExit(f"Missing or stale clip {out.name}. Run python UE5/convert.py")
            out.write_bytes(expected)
    print(f"{len(clips)} UE clips match the Web viewer")


if __name__ == "__main__":
    main()
