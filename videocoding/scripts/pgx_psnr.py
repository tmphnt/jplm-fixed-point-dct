#!/usr/bin/env python3
"""PSNR between two light fields in PGX (folders with the subfolders 0, 1 and 2, for Y, Cb and Cr).
Gives the PSNR of each channel and the weighted PSNR-YUV (6:1:1). Like in the CTC, the PSNR of each
channel is the mean of the PSNR of each view.

Usage: pgx_psnr.py <reference folder> <test folder>
"""

import math
import os
import sys
from array import array


def read_pgx(path):
    """Reads a 16-bit PGX file. Returns (samples, bit depth)."""
    with open(path, "rb") as f:
        data = f.read()
    # the header is one line, for example "PG ML + 10 625 434"
    end_of_header = data.index(b"\n")
    header = data[:end_of_header].split()
    byte_order = header[1]           # ML = big-endian, LM = little-endian
    depth = int(header[2].lstrip(b"+-"))
    width = int(header[3])
    height = int(header[4])

    samples = array("H")  # 16-bit unsigned
    start = end_of_header + 1
    samples.frombytes(data[start:start + width * height * 2])
    if byte_order == b"ML" and sys.byteorder == "little":
        samples.byteswap()
    return samples, depth


def psnr(reference, test, depth):
    total = 0
    for x, y in zip(reference, test):
        total += (x - y) ** 2
    mse = total / len(reference)
    if mse == 0:
        return float("inf")
    peak = (1 << depth) - 1
    return 10 * math.log10(peak * peak / mse)


def main():
    reference_folder = sys.argv[1]
    test_folder = sys.argv[2]

    channel_psnr = []
    for channel in ["0", "1", "2"]:
        names = sorted(os.listdir(os.path.join(reference_folder, channel)))
        values = []
        for name in names:
            reference, depth = read_pgx(os.path.join(reference_folder, channel, name))
            test, _ = read_pgx(os.path.join(test_folder, channel, name))
            values.append(psnr(reference, test, depth))
        channel_psnr.append(sum(values) / len(values))

    y, cb, cr = channel_psnr
    yuv = (6 * y + cb + cr) / 8
    print(f"PSNR Y {y:.3f}  Cb {cb:.3f}  Cr {cr:.3f}  YUV(6:1:1) {yuv:.3f}  ({len(names)} views)")


if __name__ == "__main__":
    main()
