#!/usr/bin/env python3
"""Pad a ROM image to a fixed size with 0xFF, failing if it is larger."""
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
size = int(sys.argv[2])
data = path.read_bytes()
if len(data) > size:
    sys.exit(f"{path} is {len(data)} bytes, over the {size}-byte limit")
path.write_bytes(data + b"\xff" * (size - len(data)))
print(f"{path}: {len(data)} -> {size} bytes")
