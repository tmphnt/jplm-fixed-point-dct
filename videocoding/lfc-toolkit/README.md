# JPEG Pleno LFC Toolkit

The JPEG Pleno Light Field Coding Common Test Conditions Toolkit (JPEG Pleno LFC Toolkit) contains scripts to help running the JPEG Pleno Light Field Coding Common Test Conditions v4.0.

[TOC]

## Limitations

- Currently we support only PGX, PNG, PPM and YUV file formats.
- For PGX, PPM, and YUV, only 10 bits per sample is supported.
- For PNG, only 8 bits per sample is supported.
  - Conversion to 10 bit is done to keep the files coherent with the other formats (PGX, PPM, and YUV).
- The colour space for the PGX and YUV files is set to BT.709-6 Full range (FR).
- Only supports 4:4:4 sampling.
- Running the toolkit directly on the host (Options 2 and 3) is only supported on Linux. On macOS, including Apple Silicon, use [Option 1](#option-1-docker-compose-recommended).

## Installation & Setup

Clone this repository:

```sh
git clone https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools.git
cd jpeg-pleno-ctc-tools
```

### Prerequisites

The following software must be installed before proceeding:

- docker
- docker compose (available in most docker installations)
- ffmpeg
- imagemagick
- gcc
- git
- pip
- python3 (3.12)
- [UV](#option-1-uv-recommended) or [venv](#option-2-python-venv)

> :information_source: If the user executes the scripts with [Option 1](#option-1-docker-compose-recommended), the only dependency that needs to be pre-installed is docker and docker compose.


### Option 1: Docker Compose (**Recommended**)

To allow full reproducibility, we compiled the main dependencies (gcc, python, ffmpeg and imagemagick) with the correct versions into a Docker Image (`Dockerfile`) in the root folder.

If Docker is not installed, follow the [installation guide](https://docs.docker.com/engine/install/ubuntu/) and the [post-installation steps](https://docs.docker.com/engine/install/linux-postinstall/).

> :warning: The authors **highly suggest** the usage of Docker Compose. In order to run the scripts using this option, check the CLI command in **[CLI.md](CLI.md)**.

#### macOS and ARM (Apple Silicon)

On ARM machines (e.g., Macs with Apple Silicon), Docker builds a native `arm64` image. Netflix only releases the VMAF v2.2.1 binary for x86-64, so on ARM the `Dockerfile` builds VMAF v2.2.1 from source, at the same commit (`9451ff4`). Together with the x265 settings described in [x265 without assembly](#x265-without-assembly), the encoded files and quality metrics are identical to the ones obtained on x86-64.

> :information_source: Alternatively, the x86-64 image can be built with `docker build --platform linux/amd64`. It runs through emulation, which is considerably slower.

### Option 2: UV

UV is a fast, modern package and dependency manager written in Rust. It automatically manages virtual environments and installs dependencies — no manual activation needed.

**Install UV** via the [official guide](https://docs.astral.sh/uv/getting-started/installation/), or install version 0.10.7 directly:

```sh
curl -LsSf https://astral.sh/uv/0.10.7/install.sh | sh
uv --version  # verify installation
```

### Option 3: Python venv

If you prefer a [standard Python virtual environment](https://docs.python.org/3/library/venv.html):

```sh
python3 -m venv ctc
source ctc/bin/activate
pip install -r requirements.txt
pip install -e .
```

To deactivate when done:

```sh
deactivate
```

> :information_source: If the requirements installation fails, check your Python version (3.12 required).

---

## Running Scripts

For the full CLI reference — flags, commands, and usage examples — see **[CLI.md](CLI.md)**.

---

## Docker: Building Codecs

x265, the anchor codec used in CTC v4.0, produces encoded files with different MD5 checksums depending on the compiler version. To ensure reproducibility during cross-checks, **we strongly recommend building codecs inside the provided Docker container**.

> :warning: This step only needs to be done if you have not opted for [Option 1](#option-1-docker-compose-recommended). If you will proceed to execute the script with the `toolkit` Docker Compose, you do not need to reproduce this. Another **important warning** is that this approach will only work with Options 2 or 3 if the GLIBC version on your machine meets the minimum required version used to build the codec binaries (GLIBC >= 2.41).

### Setup

If Docker is not installed, follow the [installation guide](https://docs.docker.com/engine/install/ubuntu/) and the [post-installation steps](https://docs.docker.com/engine/install/linux-postinstall/).

From the `lfc_toolkit` folder, build the image:

```sh
cd lfc_toolkit
docker build -t codecs-compilation .
```

> :warning: Run `docker` **without** `sudo`. If you can't, follow the [post-installation steps](https://docs.docker.com/engine/install/linux-postinstall/) to fix permissions — otherwise the build step will fail.

### Disabling Docker for Build

If needed, you can build codecs without Docker by setting the following in your configuration file:

```json
"codecs": {
    "use-docker-for-build": false
}
```

> :warning: This makes results dependent on your local GCC version. We recommend GCC 14.3.0 (same as the container). **You must report this deviation with your results.**

### x265 without assembly

x265 contains two versions of its most expensive functions: a portable C version and hand-written SIMD assembly versions (SSE/AVX on x86-64, compiled with NASM; NEON/SVE on ARM). x265 writes the build information and the detected CPU capabilities (`cpuid`) into the bitstream (SEI message), so the MD5 of the encoded files changes depending on whether the assembly is used and on which CPU the encoder runs.

To keep the bitstreams identical across machines and architectures, the anchor x265 is always built and executed **without assembly**:

- `-DENABLE_ASSEMBLY=OFF` is added to the build options. If a configuration file overrides `build_options` without setting `ENABLE_ASSEMBLY`, the toolkit adds it automatically.
- `--no-asm` is passed to both encoding passes, which forces `cpuid=0`.
- `-DCMAKE_CXX_FLAGS=-ffp-contract=off` prevents the compiler from fusing floating-point multiply-adds on ARM, keeping the rounding consistent with x86-64. It has no effect on x86-64.
- On ARM64 only, the toolkit adds `-DCROSS_COMPILE_ARM64=ON`. Otherwise, x265 detects the features of the CPU that builds it and compiles all the code with a matching `-march` (e.g., `armv8.2-a+dotprod`), making the binary depend on the build machine. With this option, the code targets the baseline ARMv8-A on any ARM machine.

Encoded files can be checked with `strings <file>.h265 | grep x265`: the build information must contain `[noasm]` and the options must contain `cpuid=0`.

---

## Configuration File

All scripts are driven by a JSON configuration file. A basic example is provided at [`lfc_toolkit/examples/configuration-base-example.json`](lfc_toolkit/examples/configuration-base-example.json). A more complete example, with all functionalities, is provided at [`lfc_toolkit/examples/configuration-complete-example.json`](lfc_toolkit/examples/configuration-complete-example.json). The full documentation is available at the repository's Gitlab Page.


> :information_source: For first executions, we suggest you to use the `configuration-base-example.json`, updating only the paths of `raw-path` and `ce-path` to match your machine.

### Aliases

Aliases let you define reusable path variables to avoid repetition:

```json
{
    "aliases": {
        "raw-path": "/home/my-user-name/RAW/lightfields",
        "ce-path":  "/home/my-user-name/JPEG/Pleno/ce16"
    }
}
```

These can then be referenced anywhere in the config using `${alias-name}`:

```json
{
    "raw_paths": {
        "ppm":      "${raw-path}/PPM",
        "ppm11x11": "${raw-path}/PPM_lenslets_11x11",
        "yuv":      "${raw-path}/YUV/serpentine",
        "pgx":      "${raw-path}/PGX"
    }
}
```

There is also a built-in `${base-path}` alias that resolves to the scripts source folder.

---

## Available Scripts

### 1. Run All Scripts

Runs all processing steps in the correct order (conversion → codecs → metrics → plots → heatmaps):

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce
```

> :warning: Running the toolkit on all light fields in the CTC requires approximately 273 GB of storage space.

### 2. Format Conversion: PPM → YUV/PGX

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce \
-convert
```

> :information_source: Requires PPM files or an internet connection to download them from the [JPEG Pleno Light Field Dataset](https://plenodb.jpeg.org/lf/pleno_lf).

> :warning: If the download fails due to an SSL certificate verification error against `plenodb.jpeg.org`, add `"ignore-ssl-for-download": true` to your configuration file to disable certificate verification for the download. **This is not recommended and is not secure**, as it makes the connection vulnerable to man-in-the-middle attacks. Only use it as a last resort.

### 3. Codec Execution

Encodes and decodes using all codecs listed under `"codecs"` → `"run"` in your configuration:

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce \
-codecs
```

> :information_source: JPLM requires PGX files; x265 requires YUV files.

#### Available Codecs

##### JPLM

The JPEG PLeno Model (`jplm`) is cloned by default to `${base-path}/../temporary/jpeg-pleno-refsw`. Overriding the `path` configuration is recommended. The JPLM version used by default is `3.0.0-m112`.

For the CTC, JPLM must be used with default parameters. To test custom parameters, create an inheriting codec entry:

```json
"jplm-pnt": {
    "inherit": "jplm",
    "results": "${ce-path}/results/jplm_pnt_results",
    "kwargs": {
        "extra_params": "-pnt"
    },
    "rd_preferences": {
        "title": "JPLM - PNT",
        "color": "orange",
        "marker": "X"
    }
}
```

##### x265

The scripts use by default the version 4.0 of the codec x265.

#### Decoded File Conversions

After decoding, the toolkit can automatically convert outputs to additional formats. Configure this under the codec's `decoded_conversions` key:

```json
"codecs": {
    "jplm": {
        "decoded_conversions": ["yuv", "ppm"]
    }
}
```

By default no conversions are performed. If a quality metric requires a specific format, the conversion is handled automatically.

### 4. Quality Metrics

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce \
-metrics
```

> :information_source: Requires the original raw files and the decoded codec output.

#### Available Metrics

**From YUV files (BT.709-FR)** — computed via [VMAF](https://github.com/Netflix/vmaf):

| Metric | Description |
|--------|-------------|
| `psnr_y` | Peak Signal-to-Noise Ratio (PSNR) of the Y channel |
| `psnr_cb` | PSNR of the Cb (U) channel |
| `psnr_cr` | PSNR of the Cr (V) channel |
| `psnr_yuv_average` | Average PSNR across Y, U, V (equal weights) |
| `psnr_yuv_weighted` | Weighted PSNR: $\frac{6 \times PSNR_Y + PSNR_{Cb} + PSNR_{Cr}}{8}$ |
| `float_ssim` | Structural Similarity Index (SSIM) |
| `float_ssim_db` | SSIM with log adjustment|
| `vmaf` | Video Multimethod Assessment Fusion (VMAF) |
| `vmaf_db` | VMAF with log adjustment |

The CTC requires: PSNR Y, PSNR YUV (weighted), SSIM, and VMAF.

> :information_source: Custom metrics can be added by creating a metric wrapper and declaring it in the configuration file, for cases they are not computed by the VMAF tool.

### 5. Rate-Distortion Plots

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce \
-rd-plots
```

> :information_source: Requires quality metrics reports and encoded files (for rate data).

Customization options are available for markers, curve color, figure size, figure format (e.g., pdf, png) and interpolation method.

### 6. Quality Heatmaps

```sh
export LFC_DATA_DIR="../lfc-test" && \
docker compose run --rm lfc-toolkit \
--configuration "path/to/cfg" \
--raw-path /data/raw --ce-path /data/ce \
-heatmaps
```

> :information_source: Requires quality metrics reports.