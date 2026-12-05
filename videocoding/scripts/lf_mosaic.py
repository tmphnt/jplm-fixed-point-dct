#!/usr/bin/env python3
"""Mosaic of a light field: puts each view in its position (row t, column s) of a grid
and saves everything in a single PNG.

It is useful to check at a glance whether the views are in the right order, whether the crop
is in the right place and whether the colours make sense. Neighbour views should be almost
the same, with a small shift (parallax); a view out of place shows up as a "jump" in the grid.

Usage:
    python3 videocoding/scripts/lf_mosaic.py INPUT -o output.png [options]

INPUT can be:
  * a folder with PPM views (XXX_YYY.ppm), e.g. videocoding/work/raw/PPM/greek
  * a .zip with PPM views, e.g. videocoding/work/raw/PPM/Bikes.zip (no need to extract it)
  * a PGX folder of the JPLM/toolkit, with the subfolders 0/ 1/ 2/ (Y, Cb, Cr) and the files
    XXX_YYY.pgx, e.g. .../RAW/lightfields/PGX/greek (original) or
    .../results/jplm_results/greek/decoded/pgx/greek_12 (decoded)

File names: XXX_YYY = column_row (s_t), like in the JPLM and in the toolkit.

Examples:
    # all of Bikes (15x15 views), straight from the zip
    python3 videocoding/scripts/lf_mosaic.py videocoding/work/raw/PPM/Bikes.zip -o bikes_15x15.png
    # only the 8x8 views starting at column 3 and row 3 (preview of a crop)
    python3 videocoding/scripts/lf_mosaic.py videocoding/work/raw/PPM/Bikes.zip --first-col 3 --first-row 3 \\
        --cols 8 --rows 8 -o bikes_8x8.png
    # views decoded by the JPLM (PGX YCbCr)
    python3 videocoding/scripts/lf_mosaic.py .../decoded/pgx/greek_005 -o greek_005.png

Only uses the Python standard library (no numpy or Pillow).
"""

import argparse
import math
import os
import re
import struct
import sys
import zipfile
import zlib

NAME_RE = re.compile(r"^(\d+)_(\d+)\.(ppm|pgx)$", re.IGNORECASE)

# 3x5 font for the view labels (digits and '_').
FONT = {
    "0": ["111", "101", "101", "101", "111"],
    "1": ["010", "110", "010", "010", "111"],
    "2": ["111", "001", "111", "100", "111"],
    "3": ["111", "001", "111", "001", "111"],
    "4": ["101", "101", "111", "001", "001"],
    "5": ["111", "100", "111", "001", "111"],
    "6": ["111", "100", "111", "101", "111"],
    "7": ["111", "001", "001", "001", "001"],
    "8": ["111", "101", "111", "101", "111"],
    "9": ["111", "101", "111", "001", "111"],
    "_": ["000", "000", "000", "000", "111"],
}

BACKGROUND = (40, 40, 40)
MISSING = (160, 30, 30)


# ---------------------------------------------------------------- reading the file formats

def parse_ppm_header(data):
    """Returns (width, height, maxval, position of the first pixel byte) of a P6 PPM."""
    tokens = []
    pos = 0
    n = len(data)
    while len(tokens) < 4:
        while pos < n and data[pos] in b" \t\r\n":
            pos += 1
        if pos < n and data[pos] == ord("#"):  # comment until the end of the line
            while pos < n and data[pos] not in b"\r\n":
                pos += 1
            continue
        start = pos
        while pos < n and data[pos] not in b" \t\r\n":
            pos += 1
        tokens.append(data[start:pos])
    pos += 1  # exactly one whitespace character after the maxval
    if tokens[0] != b"P6":
        raise ValueError("only binary colour PPM (P6) is supported, found %r" % tokens[0])
    return int(tokens[1]), int(tokens[2]), int(tokens[3]), pos


PGX_RE = re.compile(rb"^PG\s+(ML|LM)\s*([+-]?)\s*(\d+)\s+(\d+)\s+(\d+)")


def parse_pgx_header(data):
    """Returns (width, height, bits, signed, big_endian, position of the data) of a PGX."""
    end = data.index(b"\n")
    m = PGX_RE.match(data[:end])
    if not m:
        raise ValueError("unexpected PGX header: %r" % data[:end])
    endian, sign, depth, width, height = m.groups()
    return int(width), int(height), int(depth), sign == b"-", endian == b"ML", end + 1


class PPMView:
    """An RGB view in PPM (8 or 16 bits per sample; 16 bits is big-endian)."""

    def __init__(self, data):
        self.data = data
        self.width, self.height, self.maxval, self.offset = parse_ppm_header(data)
        self.bytes_per_sample = 2 if self.maxval > 255 else 1
        self.description = "PPM RGB, maxval %d" % self.maxval

    def rgb8(self, row, col):
        d, b = self.data, self.bytes_per_sample
        p = self.offset + (row * self.width + col) * 3 * b
        if b == 2:
            r, g, bl = (d[p] << 8) | d[p + 1], (d[p + 2] << 8) | d[p + 3], (d[p + 4] << 8) | d[p + 5]
        else:
            r, g, bl = d[p], d[p + 1], d[p + 2]
        m = self.maxval
        return r * 255 // m, g * 255 // m, bl * 255 // m


class PGXChannel:
    def __init__(self, data):
        self.data = data
        (self.width, self.height, self.depth, self.signed,
         self.big_endian, self.offset) = parse_pgx_header(data)
        self.bytes_per_sample = 1 if self.depth <= 8 else (2 if self.depth <= 16 else 4)
        self.byteorder = "big" if self.big_endian else "little"

    def value(self, row, col):
        b = self.bytes_per_sample
        p = self.offset + (row * self.width + col) * b
        return int.from_bytes(self.data[p:p + b], self.byteorder, signed=self.signed)


class PGXView:
    """A PGX view of the JPLM: 3 files (Y, Cb, Cr) in BT.709 full range, or only Y."""

    def __init__(self, channel_datas, luma_only):
        self.channels = [PGXChannel(d) for d in channel_datas]
        first = self.channels[0]
        self.width, self.height, self.depth = first.width, first.height, first.depth
        for ch in self.channels[1:]:
            if (ch.width, ch.height) != (self.width, self.height):
                raise ValueError("PGX channels with different sizes")
        self.maxv = (1 << self.depth) - 1
        self.luma_only = luma_only or len(self.channels) < 3
        kind = "only Y (grey)" if self.luma_only else "YCbCr BT.709 full range -> RGB"
        self.description = "PGX %d bits, %s" % (self.depth, kind)

    def rgb8(self, row, col):
        m = self.maxv
        y = self.channels[0].value(row, col)
        if self.luma_only:
            v = max(0, min(m, y)) * 255 // m
            return v, v, v
        off = 1 << (self.depth - 1)
        cb = self.channels[1].value(row, col) - off
        cr = self.channels[2].value(row, col) - off
        r = y + 1.5748 * cr
        g = y - 0.187324 * cb - 0.468124 * cr
        b = y + 1.8556 * cb
        return tuple(int(max(0.0, min(float(m), v)) * 255 / m + 0.5) for v in (r, g, b))


# ---------------------------------------------------------------- finding the views

class ViewSource:
    """Finds the views of the input. self.views is {(column, row): file name},
    and load(key) reads a view."""

    def __init__(self, path, luma_only):
        self.path = path
        self.luma_only = luma_only
        self.views = {}
        if path.lower().endswith(".zip"):
            self.kind = "zip"
            self.zip = zipfile.ZipFile(path)
            names = [n for n in self.zip.namelist() if n.lower().endswith(".ppm")]
        elif os.path.isdir(os.path.join(path, "0")):
            self.kind = "pgx"
            # subfolders 0, 1 and 2 (Y, Cb and Cr); with --luma, only 0
            self.channel_dirs = []
            for c in ("0", "1", "2"):
                if os.path.isdir(os.path.join(path, c)):
                    self.channel_dirs.append(os.path.join(path, c))
            if luma_only:
                self.channel_dirs = self.channel_dirs[:1]
            names = [n for n in os.listdir(self.channel_dirs[0]) if n.lower().endswith(".pgx")]
        elif os.path.isdir(path):
            self.kind = "ppm"
            names = [n for n in os.listdir(path) if n.lower().endswith(".ppm")]
        else:
            raise SystemExit("input not found or unknown format: %s" % path)

        for name in names:
            m = NAME_RE.match(os.path.basename(name))
            if m:
                col, row = int(m.group(1)), int(m.group(2))
                self.views[(col, row)] = name
        if not self.views:
            raise SystemExit("no XXX_YYY.ppm/.pgx view found in %s" % path)

    def load(self, key):
        """Reads the view (column, row), or returns None if it does not exist."""
        name = self.views.get(key)
        if name is None:
            return None
        if self.kind == "zip":
            return PPMView(self.zip.read(name))
        if self.kind == "ppm":
            return PPMView(_read(os.path.join(self.path, name)))
        channel_datas = [_read(os.path.join(d, name)) for d in self.channel_dirs]
        return PGXView(channel_datas, self.luma_only)


def _read(path):
    with open(path, "rb") as f:
        return f.read()


# ---------------------------------------------------------------- drawing and PNG

def draw_label(canvas, canvas_w, x0, y0, text, pixel=2):
    """Writes `text` in white on a black rectangle, starting at (x0, y0)."""
    char_w, char_h = 4 * pixel, 5 * pixel
    box_w, box_h = len(text) * char_w + pixel, char_h + 2 * pixel
    for yy in range(box_h):
        for xx in range(box_w):
            p = ((y0 + yy) * canvas_w + (x0 + xx)) * 3
            canvas[p:p + 3] = b"\x00\x00\x00"
    for i, ch in enumerate(text):
        glyph = FONT.get(ch)
        if glyph is None:
            continue
        for gy, line in enumerate(glyph):
            for gx, bit in enumerate(line):
                if bit != "1":
                    continue
                for dy in range(pixel):
                    for dx in range(pixel):
                        x = x0 + pixel + i * char_w + gx * pixel + dx
                        y = y0 + pixel + gy * pixel + dy
                        p = (y * canvas_w + x) * 3
                        canvas[p:p + 3] = b"\xff\xff\xff"


def write_png(path, width, height, rgb):
    raw = b"".join(b"\x00" + bytes(rgb[y * width * 3:(y + 1) * width * 3]) for y in range(height))

    def chunk(kind, payload):
        crc = zlib.crc32(kind + payload) & 0xFFFFFFFF
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", crc)

    png = (b"\x89PNG\r\n\x1a\n"
           + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
           + chunk(b"IDAT", zlib.compress(raw, 6))
           + chunk(b"IEND", b""))
    with open(path, "wb") as f:
        f.write(png)


# ---------------------------------------------------------------- main

def main():
    ap = argparse.ArgumentParser(
        description="Mosaic of the views of a light field (PPM, zip of PPM or PGX of the JPLM).")
    ap.add_argument("input", help="PPM folder, .zip of PPM or PGX folder with the subfolders 0/1/2")
    ap.add_argument("-o", "--output", required=True, help="output PNG file")
    ap.add_argument("--first-col", type=int, help="first column (s) to show (default: the smallest)")
    ap.add_argument("--first-row", type=int, help="first row (t) to show (default: the smallest)")
    ap.add_argument("--cols", type=int, help="how many columns to show (default: all)")
    ap.add_argument("--rows", type=int, help="how many rows to show (default: all)")
    ap.add_argument("--scale", type=int,
                    help="reduction of each view (1 of every N pixels); default: the smallest N "
                         "that keeps the mosaic at most --max-width pixels wide")
    ap.add_argument("--max-width", type=int, default=2400, help="maximum width of the mosaic (default 2400)")
    ap.add_argument("--gap", type=int, default=4, help="space between views, in pixels (default 4)")
    ap.add_argument("--luma", action="store_true", help="PGX: show only Y, in grey")
    ap.add_argument("--no-labels", action="store_true", help="do not write column_row on each view")
    args = ap.parse_args()

    source = ViewSource(args.input, args.luma)
    all_cols = sorted({c for c, _ in source.views})
    all_rows = sorted({r for _, r in source.views})

    first_col = args.first_col if args.first_col is not None else all_cols[0]
    first_row = args.first_row if args.first_row is not None else all_rows[0]
    n_cols = args.cols if args.cols else all_cols[-1] - first_col + 1
    n_rows = args.rows if args.rows else all_rows[-1] - first_row + 1
    cols = list(range(first_col, first_col + n_cols))
    rows = list(range(first_row, first_row + n_rows))

    # The first existing view sets the size and the format.
    first_key = None
    for r in rows:
        for c in cols:
            if first_key is None and (c, r) in source.views:
                first_key = (c, r)
    if first_key is None:
        raise SystemExit("no view inside the requested range (columns %d-%d, rows %d-%d)"
                         % (cols[0], cols[-1], rows[0], rows[-1]))
    reference = source.load(first_key)
    view_w, view_h = reference.width, reference.height

    if args.scale:
        scale = args.scale
    else:
        # the smallest N that keeps the mosaic at most --max-width pixels wide
        scale = max(1, math.ceil(n_cols * view_w / args.max_width))
    tile_w, tile_h = view_w // scale, view_h // scale
    gap = args.gap
    canvas_w = n_cols * tile_w + (n_cols + 1) * gap
    canvas_h = n_rows * tile_h + (n_rows + 1) * gap
    canvas = bytearray(bytes(BACKGROUND) * (canvas_w * canvas_h))

    print("Input:    %s" % args.input)
    print("Format:   %s" % reference.description)
    print("Views on disk: %d (columns %d-%d, rows %d-%d)"
          % (len(source.views), all_cols[0], all_cols[-1], all_rows[0], all_rows[-1]))
    print("Mosaic:   %d x %d views (columns %d-%d, rows %d-%d), each %dx%d px"
          % (n_cols, n_rows, cols[0], cols[-1], rows[0], rows[-1], view_w, view_h))
    print("Scale:    1 of every %d pixels -> thumbnails of %dx%d; PNG of %dx%d"
          % (scale, tile_w, tile_h, canvas_w, canvas_h))

    missing, wrong_size = [], []
    sample_offset = scale // 2
    for i, row in enumerate(rows):
        for j, col in enumerate(cols):
            x0 = gap + j * (tile_w + gap)
            y0 = gap + i * (tile_h + gap)
            exists = (col, row) in source.views
            if (col, row) == first_key:
                view = reference  # already read
            else:
                view = source.load((col, row))
            if view is not None and (view.width, view.height) != (view_w, view_h):
                wrong_size.append((col, row, view.width, view.height))
                view = None
            if view is None:
                if not exists:
                    missing.append((col, row))
                fill = bytes(MISSING) * tile_w
                for ty in range(tile_h):
                    p = ((y0 + ty) * canvas_w + x0) * 3
                    canvas[p:p + tile_w * 3] = fill
                continue
            for ty in range(tile_h):
                vr = ty * scale + sample_offset
                p = ((y0 + ty) * canvas_w + x0) * 3
                line = bytearray(tile_w * 3)
                for tx in range(tile_w):
                    line[tx * 3:tx * 3 + 3] = bytes(view.rgb8(vr, tx * scale + sample_offset))
                canvas[p:p + tile_w * 3] = line
            if not args.no_labels and tile_w >= 40 and tile_h >= 16:
                draw_label(canvas, canvas_w, x0 + 2, y0 + 2, "%03d_%03d" % (col, row))
        sys.stdout.write("\r  row %d of %d" % (i + 1, n_rows))
        sys.stdout.flush()
    print()

    write_png(args.output, canvas_w, canvas_h, canvas)
    print("Saved:    %s" % args.output)
    if missing:
        print("WARNING: %d missing view(s) (in red): %s"
              % (len(missing), ", ".join("%03d_%03d" % m for m in missing)))
    if wrong_size:
        print("WARNING: view(s) with a different size (in red): %s"
              % ", ".join("%03d_%03d=%dx%d" % w for w in wrong_size))
    if not missing and not wrong_size:
        print("All views in the range exist and have the same size.")


if __name__ == "__main__":
    main()
