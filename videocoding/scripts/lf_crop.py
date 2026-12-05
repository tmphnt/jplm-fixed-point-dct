#!/usr/bin/env python3
"""Crops a light field (PPM views), both in views and in pixels, for the 8x8x8x8 DCT tests.

Reads the views from a zip (like the ones of the JPEG Pleno database) or from a folder.
It keeps the views with column in [first_col, first_col + cols) and row in [first_row, first_row + rows),
crops each view to its top-left height x width pixels, and writes them renumbered from 000_000
(the names are COL_ROW, like in the CTC). The PPM maxval (for example 1023, with 16-bit samples) is kept.

Example (Bikes, from 15x15 views to the central 8x8 of the 11x11 of the CTC, with 432x624 pixels):
  lf_crop.py Bikes.zip out/Bikes_crop8 --first-col 3 --first-row 3 \\
      --cols 8 --rows 8 --height 432 --width 624

Only uses the Python standard library.
"""

import argparse
import hashlib
import json
import os
import re
import sys
import zipfile

# view file names: XXX_YYY.ppm (column_row)
NAME = re.compile(r"(?:^|/)(\d{3})_(\d{3})\.ppm$")


def parse_ppm(data):
    """Reads the header of a binary PPM (P6) and returns (width, height, maxval, position of the first pixel byte)."""
    # the header has 4 fields (P6, width, height, maxval) separated by whitespace, and can have comments (#)
    fields = []
    i = 0
    while len(fields) < 4:
        # skips whitespace
        while data[i:i + 1].isspace():
            i += 1
        # skips a comment until the end of the line
        if data[i:i + 1] == b"#":
            while data[i:i + 1] not in (b"\n", b""):
                i += 1
            continue
        # reads one field
        start = i
        while not data[i:i + 1].isspace():
            i += 1
        fields.append(data[start:i])

    if fields[0] != b"P6":
        raise ValueError("only binary PPM (P6) is supported")
    width = int(fields[1])
    height = int(fields[2])
    maxval = int(fields[3])
    # there is exactly one whitespace character between the maxval and the pixels
    return width, height, maxval, i + 1


def crop_view(data, height, width):
    """Keeps the top-left height x width pixels of a view.
    Returns the new PPM and (original width, original height, maxval)."""
    original_width, original_height, maxval, offset = parse_ppm(data)
    if height > original_height or width > original_width:
        raise ValueError(f"view is {original_width}x{original_height}, smaller than the crop {width}x{height}")

    if maxval > 255:
        bytes_per_sample = 2
    else:
        bytes_per_sample = 1
    row_bytes = original_width * 3 * bytes_per_sample  # 3 samples (R, G, B) per pixel
    kept_bytes = width * 3 * bytes_per_sample

    out = bytearray(f"P6\n{width} {height}\n{maxval}\n".encode())
    for row in range(height):
        start = offset + row * row_bytes
        out += data[start:start + kept_bytes]
    return bytes(out), (original_width, original_height, maxval)


def list_views(source):
    """Finds the views of the light field. Returns {(column, row): file name or path}."""
    views = {}
    if zipfile.is_zipfile(source):
        names = zipfile.ZipFile(source).namelist()
    else:
        names = os.listdir(source)
    for name in names:
        match = NAME.search(name)
        if match:
            column = int(match.group(1))
            row = int(match.group(2))
            views[(column, row)] = name
    return views


def read_view(source, name):
    """Reads one view, from the zip or from the folder."""
    if zipfile.is_zipfile(source):
        with zipfile.ZipFile(source) as z:
            return z.read(name)
    with open(os.path.join(source, name), "rb") as f:
        return f.read()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("source", help="zip or folder with XXX_YYY.ppm views (COL_ROW)")
    parser.add_argument("output", help="output folder")
    parser.add_argument("--first-col", type=int, required=True)
    parser.add_argument("--first-row", type=int, required=True)
    parser.add_argument("--cols", type=int, default=8)
    parser.add_argument("--rows", type=int, default=8)
    parser.add_argument("--height", type=int, required=True, help="pixels kept (top rows)")
    parser.add_argument("--width", type=int, required=True, help="pixels kept (left columns)")
    args = parser.parse_args()

    views = list_views(args.source)
    os.makedirs(args.output, exist_ok=True)

    # the manifest says where each cropped view came from, with its MD5
    manifest = {"source": os.path.abspath(args.source), "views": {}, "args": vars(args)}
    original = None  # (width, height, maxval) of the first view, all the others must be the same

    for row in range(args.rows):
        for col in range(args.cols):
            original_col = args.first_col + col
            original_row = args.first_row + row
            original_name = f"{original_col:03d}_{original_row:03d}.ppm"
            if (original_col, original_row) not in views:
                sys.exit(f"missing view {original_col:03d}_{original_row:03d} in {args.source}")

            data = read_view(args.source, views[(original_col, original_row)])
            cropped, info = crop_view(data, args.height, args.width)
            if original is None:
                original = info
            elif info != original:
                sys.exit(f"view {(original_col, original_row)} has a different size/maxval: {info} != {original}")

            out_name = f"{col:03d}_{row:03d}.ppm"
            with open(os.path.join(args.output, out_name), "wb") as f:
                f.write(cropped)
            manifest["views"][out_name] = {"from": original_name, "md5": hashlib.md5(cropped).hexdigest()}

    manifest["original_view"] = {"width": original[0], "height": original[1], "maxval": original[2]}
    # the manifest is saved next to the output folder (not inside it, so that the folder only has views)
    with open(os.path.normpath(args.output) + ".manifest.json", "w") as f:
        json.dump(manifest, f, indent=1)
    print(f"{args.output}: {args.cols}x{args.rows} views of {args.width}x{args.height} "
          f"(from {original[0]}x{original[1]}, maxval {original[2]})")


if __name__ == "__main__":
    main()
