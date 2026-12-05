#!/usr/bin/env python3
"""Runs the experiments of the fixed-point 4D DCT project with the LFC toolkit.

    python3 videocoding/run.py setup                      # Docker image (toolkit + compilers)
    python3 videocoding/run.py stage1 --lf Bikes          # crop of 8x8 views: A' x B'
    python3 videocoding/run.py stage2 --lf Bikes          # full LF, with padding to 16x16 views: A x B
    python3 videocoding/run.py stage3 --lf Bikes --F 8    # fixed point: B(8) x B
    python3 videocoding/run.py stage3 --lf Bikes --F 8 --crop   # fixed point on the crop: B'(8) x B'
    python3 videocoding/run.py stage4 --lf Bikes --F 8    # fixed point with the CTC blocks: A(8) x A
    python3 videocoding/run.py stage4 --lf Bikes --F 8 --crop   # the same on the crop: A'(8) x A'

Encoder configurations (all of them use the same JPLM build, only the JSON of the encoder changes):
    A      the JPLM configuration of the CTC: variable block sizes (intra-view 31x25 down to 4x4).
    B      a single block size of 8x8x8x8 (maximum = minimum = 8), with padding (border_policy 0).
    B(F)   B with "fixed_point_fractional_bits": F in the encoder JSON, so the forward DCT of the
           encoder is done in fixed point with F fractional bits. The decoder stays in floating point.
           In the files and in the toolkit it is called C<F> (for example jplm_C8).
    A(F)   A with "fixed_point_fractional_bits": F (fixed point with the variable blocks of the CTC).
           In the files and in the toolkit it is called AF<F> (for example jplm_AF8).
On a crop (<LF>_crop8, 8x8 views) they are called A', B', B'(F) and A'(F).

Everything is written in the work directory (by default videocoding/work):
    raw/PPM/        original light fields (zip, downloaded by the toolkit) and the crops
    ce/             the toolkit experiment: configurations, codec clone, results
This script only uses the Python standard library. The toolkit and the builds run in Docker.
"""

import argparse
import copy
import json
import os
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
HERE = REPO / "videocoding"
TOOLKIT = HERE / "lfc-toolkit"
JPLM_CFG = REPO / "cfg/part2/4DTransformMode"
IMAGE = os.environ.get("JPLM_VIDEOCODING_IMAGE", "jplm-videocoding")
FORK_URL = "https://github.com/tmphnt/jplm-fixed-point-dct.git"

# light field name: (common JPLM configuration, first view of the crop (column and row), view height, view width)
LIGHTFIELDS = {
    "Bikes": ("lenslet11x11", 3, 432, 624),
    "Danger_de_Mort": ("lenslet11x11", 3, 432, 624),
    "Fountain_Vincent2": ("lenslet11x11", 3, 432, 624),
    "Stone_Pillars_Outside": ("lenslet11x11", 3, 432, 624),
    "greek": ("synthetic", 0, 512, 512),
    "sideboard": ("synthetic", 0, 512, 512),
}
LENSLET_RATES = [0.015, 0.03, 0.12, 0.3, 0.96]

# title, colour and marker of each codec in the RD plots of the toolkit
STYLE = {
    "jplm_A": ("A: JPLM (CTC, variable blocks)", "black", "o"),
    "jplm_B": ("B: block 8, float", "tab:blue", "s"),
}


# ----------------------------------------------------------------------------- helpers

def run(cmd, **kwargs):
    """Prints and runs a command, stopping the script if it fails."""
    cmd = [str(c) for c in cmd]
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=True, **kwargs)


def docker(args, mounts):
    """Runs the Docker image of the project, with the given (host folder, container folder) mounts."""
    cmd = ["docker", "run", "--rm"]
    for host, guest in mounts:
        cmd.append("-v")
        cmd.append(f"{host}:{guest}")
    cmd.append(IMAGE)
    cmd.extend(args)
    run(cmd)


def bpp_str(bpp):
    """Rate as it appears in the file names, like the toolkit does (0.12 -> "12", 1.5 -> "1_5")."""
    integer_part, decimal_part = str(bpp).split(".")
    if bpp < 1.0:
        return decimal_part
    return f"{integer_part}_{decimal_part}"


def write_json(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(json.dumps(data, indent=2))


def read_json(path):
    return json.loads(Path(path).read_text())


def current_branch():
    result = subprocess.run(["git", "-C", REPO, "branch", "--show-current"],
                            capture_output=True, text=True, check=True)
    return result.stdout.strip()


class Work:
    """Folders of the work directory. In the container, raw/ is mounted at /data/raw and ce/ at /data/ce."""

    def __init__(self, root):
        self.root = Path(root).resolve()
        self.raw = self.root / "raw"
        self.ce = self.root / "ce"
        (self.raw / "PPM").mkdir(parents=True, exist_ok=True)
        self.ce.mkdir(parents=True, exist_ok=True)

    def toolkit(self, cfg, *flags):
        """Runs the toolkit with the configuration file ce/<cfg> and the given flags."""
        args = ["--configuration", f"/data/ce/{cfg}", "--raw-path", "/data/raw", "--ce-path", "/data/ce"]
        args.extend(flags)
        docker(args, [(self.raw, "/data/raw"), (self.ce, "/data/ce")])


# ----------------------------------------------------------------------------- 1. light fields

def toolkit_lf_config(name):
    """Configuration of a light field of the CTC, as the toolkit has it."""
    return read_json(TOOLKIT / "lfc_toolkit/data/ctc_configurations/lightfields" / f"{name}.json")


def target_rates(name):
    rates = toolkit_lf_config(name).get("target-rates")
    if not rates:
        rates = LENSLET_RATES  # the lenslet configurations do not list the rates
    return rates


def prepare_lightfield(work, lf, codecs):
    """Converts the light field from PPM to YUV and PGX, with the toolkit (-convert).
    For a crop, the crop is made first with lf_crop.py, from the zip of the original light field
    (which the toolkit downloads). The toolkit only converts if the configuration lists some codec."""
    base = lf.removesuffix("_crop8")
    pgx = work.ce / "RAW/lightfields/PGX" / lf
    if pgx.exists():
        return  # already converted

    write_base_config(work, [base, lf], codecs)

    if lf != base:  # it is a crop
        zip_path = work.raw / "PPM" / f"{base}.zip"
        folder_path = work.raw / "PPM" / base
        if not zip_path.exists() and not folder_path.exists():
            work.toolkit("cfg-base.json", "-convert", "-lfs", base)  # this downloads the zip

        if zip_path.exists():
            source = zip_path
        else:
            source = folder_path

        _, first_view, height, width = LIGHTFIELDS[base]
        crop_path = work.raw / "PPM" / lf
        if not crop_path.exists():
            run([sys.executable, HERE / "scripts/lf_crop.py", source, crop_path,
                 "--first-col", first_view, "--first-row", first_view, "--cols", 8, "--rows", 8,
                 "--height", height, "--width", width])

    work.toolkit("cfg-base.json", "-convert", "-lfs", lf)
    if not pgx.exists():  # the JPLM encoder does not give an error when the input is missing, so it is checked here
        sys.exit(f"conversion of {lf} failed: {pgx} does not exist")


# ----------------------------------------------------------------------------- 2. configurations

def block8(conf):
    """B: the same configuration with a single block size of 8x8x8x8 and padding."""
    conf = copy.deepcopy(conf)
    conf["border_policy"] = "0"  # padding (repeats the last valid sample)
    for kind in ("maximum", "minimum"):
        conf["transform_size"][kind] = {"intra-view": {"vertical": 8, "horizontal": 8},
                                        "inter-view": {"vertical": 8, "horizontal": 8}}
    return conf


def crop8(conf, height, width):
    """The same configuration for the crop: 8x8 views of height x width pixels.
    The block size between views also has to be 8, because there are only 8 views."""
    conf = copy.deepcopy(conf)
    conf["view_height"] = height
    conf["view_width"] = width
    conf["number_of_rows"] = 8
    conf["number_of_columns"] = 8
    for kind in ("maximum", "minimum"):
        conf["transform_size"][kind]["inter-view"] = {"vertical": 8, "horizontal": 8}
    return conf


def jplm_configs(work, base, fractional_bits=()):
    """Writes the JSON files of the JPLM encoder (one per rate) for A and B, for the full light field and
    for the crop. They start from the CTC configuration of the light field and keep its lambda; only the
    block sizes (and the number of views, for the crop) change.
    B(F) and A(F) are B and A with the number of fractional bits of the DCT added."""
    common_name, _, height, width = LIGHTFIELDS[base]
    common = read_json(JPLM_CFG / "Common" / f"{common_name}.json")
    crop = f"{base}_crop8"

    # (configuration name, light field, JSON)
    configurations = [
        ("A", base, common),
        ("B", base, block8(common)),
        ("A", crop, crop8(common, height, width)),
        ("B", crop, block8(crop8(common, height, width))),
    ]

    for rate in target_rates(base):
        rate_name = bpp_str(rate)
        ctc = read_json(JPLM_CFG / base / f"{base}_{rate_name}.json")
        for name, lf, conf in configurations:
            out = copy.deepcopy(conf)
            out["lambda"] = ctc["lambda"]  # the lambda of the CTC for this rate
            write_json(work.ce / "jplm-cfg" / name / lf / f"{lf}_{rate_name}.json", out)

            # B(F) is made from B (folder C<F>), and A(F) from A (folder AF<F>)
            for F in fractional_bits:
                if name == "B":
                    folder = f"C{F}"
                else:
                    folder = f"AF{F}"
                out_fixed = copy.deepcopy(out)
                out_fixed["fixed_point_fractional_bits"] = F
                write_json(work.ce / "jplm-cfg" / folder / lf / f"{lf}_{rate_name}.json", out_fixed)


def crop_lf_config(work, base):
    """Light field configuration of the crop for the toolkit (the crops are not in the CTC)."""
    _, _, height, width = LIGHTFIELDS[base]
    size = {"view-height": height, "view-width": width, "number-of-rows": 8, "number-of-columns": 8}
    config = {
        "name": f"{base}_crop8",
        "category": toolkit_lf_config(base)["category"],
        "original-format": "ppm",
        "original-size": size,
        "encode-size": size,
        "target-rates": target_rates(base),
        "comment": "made by videocoding/scripts/lf_crop.py",
    }
    write_json(work.ce / "lf-configs" / f"{base}_crop8.json", config)


def checksums(work):
    """Copies the checksums of the CTC conversions, adding placeholders for the crops (which are not in the CTC)."""
    folder = TOOLKIT / "lfc_toolkit/data/ctc_configurations/checksums"
    for file in folder.glob("*_md5.json"):
        data = json.loads(file.read_text())
        for name in LIGHTFIELDS:
            data[f"{name}_crop8"] = "crop-not-in-ctc"
        write_json(work.ce / "checksums" / file.name, data)


def codec(name, F, branch):
    """Codec configuration for the toolkit. All codecs use the JPLM of this repository (the same clone
    and build); they only differ in the folder of encoder JSON files (A, B, C<F> or AF<F>)."""
    jsons = name.removeprefix("jplm_")
    if name in STYLE:
        title, color, marker = STYLE[name]
    elif jsons.startswith("AF"):
        title, color, marker = f"AF: CTC blocks, fixed point F={F}", "tab:green", "D"
    else:
        title, color, marker = f"C: block 8, fixed point F={F}", "tab:red", "^"
    return {
        "inherit": "jplm",
        "repository": FORK_URL,
        "tag": branch,
        "path": "${ce-path}/codecs/jplm",
        "results": f"${{ce-path}}/results/{name}",
        "force_building": True,
        "clear_log": False,
        "build_options": ["-DCMAKE_BUILD_TYPE=Release", "-DBIT_STUFFING_WG1M109068=ON"],
        "decoded_conversions": ["yuv"],
        "keep_decoded": ["pgx", "yuv"],
        "kwargs": {"json_configuration_path": f"${{ce-path}}/jplm-cfg/{jsons}", "number_of_threads": 1},
        "rd_preferences": {"title": title, "color": color, "marker": marker},
    }


def write_base_config(work, lfs, codecs=None, stage=None, anchor=None):
    """Writes the toolkit configuration: cfg-base.json, or cfg-<stage>.json (with codecs, plots and BD-rate)."""
    if codecs is None:
        codecs = {}

    crops = []
    full_lfs = []
    for lf in lfs:
        if lf.endswith("_crop8"):
            crops.append(lf)
        else:
            full_lfs.append(lf)

    cfg = {
        "aliases": {"raw-path": "/data/raw", "ce-path": "/data/ce"},
        "lightfields": {"ctc": full_lfs, "other": crops},
        "other-lightfield-configuration-files": ["${ce-path}/lf-configs"],
        "other-quality-metrics-configuration-files": ["${base-path}/../examples/custom-metrics-compare.json"],
        "ctc-conversions-checksums": "${ce-path}/checksums",
        "raw_paths": {
            "ppm-download": "${raw-path}/PPM",
            "ppm": "${ce-path}/PPM_lenslets_11x11",
            "yuv": "${ce-path}/RAW/lightfields/YUV/serpentine",
            "yuv_check": "${ce-path}/RAW/lightfields/YUV_check/serpentine",
            "pgx": "${ce-path}/RAW/lightfields/PGX",
        },
        "ignore-ssl-for-download": True,
        "codecs": {"run": list(codecs), "use-docker-for-build": True, "configuration": codecs},
        "rd_plots": [{
            "path": f"${{ce-path}}/results/{stage}/plots",
            "format": "pdf",
            "anchor": anchor,
            "generate_json": True,
            "legend_position": "best",
            "legend_outside": True,
            "metrics": ["psnr_y", "psnr_yuv_weighted"],
            "figure_size": [6, 4],
            "bpp_logscale": True,
            "interpolation": 100,
        }],
        "quality_heatmaps": {
            "path": f"${{ce-path}}/results/{stage}/heatmaps",
            "format": "pdf",
            "show_values": False,
            "metrics": ["psnr_y", "psnr_yuv_weighted"],
        },
        "bd_reports": {
            "bd_results_path": f"${{ce-path}}/results/{stage}/bd",
            "table_formats": ["text", "csv"],
            "print_text": True,
        },
        "logs": {"yuv_and_pgx_from_ppm": "${ce-path}/execution_yuv_and_pgx_from_ppm.json"},
        "remove_yuv_from_pgx_after_check": True,
    }

    done = []
    for lf in crops:
        base = lf.removesuffix("_crop8")
        if base not in done:
            crop_lf_config(work, base)
            done.append(base)
    checksums(work)

    if stage:
        write_json(work.ce / f"cfg-{stage}.json", cfg)
    else:
        write_json(work.ce / "cfg-base.json", cfg)


# ----------------------------------------------------------------------------- 3. codecs and results

def clone(work, branch):
    """The toolkit only checks out a clone that already exists, so the clone is made (or updated) here,
    from this repository. This way the experiment runs the committed code of the current branch."""
    path = work.ce / "codecs" / "jplm"
    if not (path / ".git").exists():
        run(["git", "clone", "-q", "-b", branch, REPO, path])
    run(["git", "-C", path, "fetch", "-q", "origin", branch])
    run(["git", "-C", path, "checkout", "-q", "-B", branch, f"origin/{branch}"])


def rd_points(work, name, lf):
    """Returns [(target rate, bpp, PSNR-YUV)] of a codec on a light field, from the report of the
    toolkit (-metrics), or None if the codec was not run on this light field yet."""
    # the report is <LF>_<codec>_rd_report.json, or ..._iter_<n>.json when the metrics were computed again,
    # so the newest one is used
    folder = work.ce / "results" / name / "rd_reports"
    reports = list(folder.glob(f"{lf}_{name}_rd_report*.json"))
    reports.sort(key=lambda path: path.stat().st_mtime)
    reports.reverse()

    for report_path in reports:
        data = read_json(report_path)
        if data["lightfield_name"] != lf:
            continue
        points = []
        for target, result in data["results"].items():
            points.append((float(target), result["rate"], result["psnr_yuv_weighted"]["mean"]))
        points.sort()
        return points
    return None


def stage(work, name, lf, versions, anchor, force=False):
    """Runs the given versions ({codec name: F}) on one light field and prints the results."""
    branch = current_branch()

    codecs = {}
    for codec_name, F in versions.items():
        codecs[codec_name] = codec(codec_name, F, branch)

    prepare_lightfield(work, lf, codecs)

    fractional_bits = []
    for F in versions.values():
        if F > 0:
            fractional_bits.append(F)
    jplm_configs(work, lf.removesuffix("_crop8"), fractional_bits)

    # the toolkit expects the execution log to exist
    for codec_name in codecs:
        log = work.ce / "results" / codec_name / "execution_log_jplm.json"
        if not log.exists():
            write_json(log, [])

    # only the codecs that have no results yet are encoded (all of them with --force)
    to_run = {}
    for codec_name, conf in codecs.items():
        if force or rd_points(work, codec_name, lf) is None:
            to_run[codec_name] = conf
    if to_run:
        clone(work, branch)
        write_base_config(work, [lf], to_run, f"{name}-run", anchor)
        work.toolkit(f"cfg-{name}-run.json", "-codecs", "-metrics", "-lfs", lf)

    # RD plots and BD-rate of all the codecs of the stage
    write_base_config(work, [lf], codecs, name, anchor)
    work.toolkit(f"cfg-{name}.json", "-rd-plots", "-lfs", lf)
    report(work, name, lf, list(codecs), anchor)


def report(work, name, lf, names, anchor):
    """Prints the rate and PSNR-YUV of each codec at each target rate, and the BD-rate against the anchor."""
    print(f"\n== {name}: {lf}  (rate in bpp, PSNR-YUV in dB)")
    points = {}
    for codec_name in names:
        points[codec_name] = rd_points(work, codec_name, lf)

    header = "target   "
    for codec_name in names:
        header += f"{codec_name:>22}"
    print(header)
    for i in range(len(points[names[0]])):
        target = points[names[0]][i][0]
        line = f"{target:<9}"
        for codec_name in names:
            _, rate, psnr = points[codec_name][i]
            line += f"{rate:>12.4f}{psnr:>10.2f}"
        print(line)

    # newest BD report of the stage
    bd_reports = list((work.ce / "results" / name / "bd").glob(f"bd_report_for_anchor_{anchor}*.json"))
    bd_reports.sort(key=lambda path: path.stat().st_mtime)
    if bd_reports:
        for entry in read_json(bd_reports[-1]):
            result = entry["results"]["psnr_yuv_weighted"].get(lf)
            if result:
                print(f"BD-rate {entry['test-encoder']} x {anchor}: {result['bd-rate']:+.2f} %  "
                      f"(BD-PSNR {result['bd-distortion']:+.2f} dB)")
    print(f"plots and tables: {work.ce / 'results' / name}\n")


# ----------------------------------------------------------------------------- commands

def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("command", choices=["setup", "stage1", "stage2", "stage3", "stage4"])
    parser.add_argument("--lf", default="Bikes", choices=list(LIGHTFIELDS))
    parser.add_argument("--F", type=int, nargs="+", default=[8],
                        help="fractional bits of the encoder DCT (stage3, stage4)")
    parser.add_argument("--work", default=HERE / "work", help="work directory (default videocoding/work)")
    parser.add_argument("--force", action="store_true", help="encode again even if there are results")
    parser.add_argument("--crop", action="store_true",
                        help="stage3/stage4 on the crop (8x8 views, no padding) instead of the full light field")
    args = parser.parse_args()

    if args.command == "setup":
        run(["docker", "build", "-t", IMAGE, TOOLKIT])
        return

    work = Work(args.work)

    if args.command == "stage1":
        stage(work, "stage1", f"{args.lf}_crop8", {"jplm_A": 0, "jplm_B": 0}, "jplm_A", args.force)

    elif args.command == "stage2":
        stage(work, "stage2", args.lf, {"jplm_A": 0, "jplm_B": 0}, "jplm_A", args.force)

    else:
        # stage3: fixed point with the 8x8x8x8 block (anchor B)
        # stage4: fixed point with the blocks of the CTC (anchor A)
        if args.command == "stage3":
            anchor = "jplm_B"
            prefix = "jplm_C"
        else:
            anchor = "jplm_A"
            prefix = "jplm_AF"
        versions = {anchor: 0}
        for F in args.F:
            versions[f"{prefix}{F}"] = F

        if args.crop:  # on the crop there is no padding, so the cost of the fixed point is measured without it
            stage(work, f"{args.command}-crop", f"{args.lf}_crop8", versions, anchor, args.force)
        else:
            stage(work, args.command, args.lf, versions, anchor, args.force)


if __name__ == "__main__":
    main()
