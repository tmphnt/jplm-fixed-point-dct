# Fixed-point 4D DCT in the JPLM

Final project of INE410141 Video Coding (UFSC), by Tom Pereira Hunt.

This repository is a copy of the JPLM, the reference software of JPEG Pleno, with one change:
the encoder can compute the 4D DCT of the 4D Transform Mode (Part 2) in **fixed point**, instead of floating point.
The number of fractional bits, F, is chosen in the configuration of the encoder.
The decoder was not changed, so the `.jpl` files it generates are still read by the standard decoder.

The project compares this DCT with the original one, using a single block size of 8×8×8×8 and also the variable block sizes of the CTC.
The results are in the report.

## Quick start

You only need **Docker** and **Python 3.9 or newer**.
Everything else (the LFC toolkit, the compilers, the JPLM build and the light fields) is handled by `videocoding/run.py`, inside Docker.

```sh
git clone https://github.com/tmphnt/jplm-fixed-point-dct.git
cd jplm-fixed-point-dct

# 1. Only once: build the Docker image (takes a few minutes)
python3 videocoding/run.py setup

# 2. Run one comparison, for example the 8x8x8x8 block (B) against the CTC (A) on Bikes
python3 videocoding/run.py stage2 --lf Bikes
```

The second command downloads Bikes, builds the JPLM, encodes and decodes Bikes at the 5 rates of the CTC with A and B,
and prints the rate, the PSNR-YUV and the BD-rate of each one.
The plots and tables are saved in `videocoding/work/ce/results/stage2/`.
The other comparisons are in the next sections, and `python3 videocoding/run.py --help` shows all the options.

## What was changed

| File | What it does |
|---|---|
| `source/Lib/Part2/Common/TransformMode/FixedPointDCT4D.{h,cpp}` | The fixed-point 4D DCT (new file) |
| `source/Lib/Part2/Common/TransformMode/DCT4DBlock.cpp` | Uses the fixed-point DCT when F > 0 |
| `source/App/Encoder/Configuration/JPLMAppEncoderConfigurationLightField4DTransformMode.cpp` | The new encoder option, `fixed_point_fractional_bits` |
| `source/Lib/Part2/Encoder/TransformMode/` (configuration and `TransformPartition`) | Take F from the configuration to the DCT |
| `videocoding/` | Script that runs the experiments of the report (`run.py`), helper scripts and the LFC toolkit |

## All the experiments of the report

After `setup` (see [Quick start](#quick-start)), each comparison of the report is one command.
Each light field needs about 10 GB of free space.

```sh
python3 videocoding/run.py setup                        # only once: creates the Docker image

python3 videocoding/run.py stage1 --lf Bikes            # 8x8x8x8 block vs. CTC, on the crop of 8x8 views
python3 videocoding/run.py stage2 --lf Bikes            # 8x8x8x8 block vs. CTC, on the full light field
python3 videocoding/run.py stage3 --lf Bikes --F 3 5 8  # fixed point with the 8x8x8x8 block, B(F) vs. B
python3 videocoding/run.py stage4 --lf Bikes --F 3 5 8  # fixed point with the CTC blocks, A(F) vs. A
```

In stages 3 and 4, `--crop` does the same on the crop of 8×8 views.
The light fields used in the report are `Bikes`, `greek` and `sideboard`.
Each stage prints the rate, the PSNR-YUV and the BD-rate, and saves the plots and tables in `videocoding/work/ce/results/<stage>/`.

**Note:** `run.py` tests the **committed** code of the current branch (it clones this repository). Uncommitted changes are not included.

More details (what each stage does, the configurations A, B, B(F) and A(F), where everything is) are in [`videocoding/README.md`](videocoding/README.md).

## Using the encoder directly, without the toolkit

Build it like the normal JPLM (you need CMake 3.10+ and a C++17 compiler):

```sh
mkdir build && cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j8
```

The programs are in `bin/`. To use the fixed-point DCT, put the number of fractional bits in the JSON configuration of the encoder:

```json
"fixed_point_fractional_bits": 8
```

or pass it on the command line: `--fixed_point_fractional_bits 8`. It goes from 1 to 18. With 0, the default, the encoder uses the original floating-point DCT.

Example with Bikes, 8×8×8×8 blocks and F = 8 (running from inside `build/`):

```sh
../bin/jpl-encoder-bin --config ../videocoding/example/Bikes_015_block8.json \
    --input <PGX folder of Bikes> --output bikes.jpl --fixed_point_fractional_bits 8
mkdir bikes_decoded      # the decoder needs the folder to exist
../bin/jpl-decoder-bin --input bikes.jpl --output bikes_decoded
```

- `videocoding/example/Bikes_015_block8.json` is the configuration B of Bikes at 0.015 bpp: the one of the CTC, with 8×8×8×8 blocks and padding (`border_policy` 0).
  `run.py` generates these files for all light fields and rates, in `videocoding/work/ce/jplm-cfg/`.
- The input is the light field in PGX (folders `0`, `1` and `2`, for Y, Cb and Cr).
  After running any stage of `run.py`, it is in `videocoding/work/ce/RAW/lightfields/PGX/<light field>`.

## Credits

- **JPLM** (JPEG Pleno Reference Software, ISO/IEC JTC 1/SC 29/WG 1), version v3.0.0-m112. Its original README is right below.
- **Padding fix:** the patch `jplm_tcc.patch`, by Fillipi M. C. de Souza (repository `fillipimangrich/tcc-files`), applied without changes.
- **LFC toolkit** (`videocoding/lfc-toolkit/`): copy of [jpeg-pleno-ctc-tools](https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools), commit `22fe9ba`, with a change to run on ARM processors (Apple Silicon).

---

JPEG PLeno Model (JPLM)
===

[TOC]


# Part 4, Reference software

Provides reference implementations for the standardized technologies within the JPEG Pleno framework for purpose of reference for prospective implementers of the standard and compliance testing.


# Scope of the project

This software was developed to be recognized by ISO/IEC as the JPEG Pleno Reference Software (JPEG Pleno Part 4).


# JPEG Pleno

JPEG Pleno aims to provide a standard framework for representing new imaging modalities, such as texture-plus-depth, [light field](https://jpeg.org/jpegpleno/lightfield.html), [point cloud](https://jpeg.org/jpegpleno/pointcloud.html), and [holographic imaging](https://jpeg.org/jpegpleno/holography.html). 
Such imaging should be understood as light representations inspired by the plenoptic function, regardless of which model captured or created all or part of the content. [Read more](https://jpeg.org/jpegpleno/index.html)


# Licence

[![badge-license]][link-license]


# Prerequisites

- Compiler
  - Tested with gcc 9. 
  - Must support C++ 17.
- CMake
  - Minimum version: 3.10
- Git
  - Git is required for cloning external dependencies during the build process.
- latex (optional)
  - Latex is required for generating the documentation.
- Doxygen
  - Tested with version 1.11.0


# Quickstart

After building this project, you can use the provided software to encode and decode plenoptic images. 


## Build instructions

```bash
git clone https://gitlab.com/wg1/jpeg-pleno-refsw.git
cd jpeg-pleno-refsw/
mkdir -p build && cd build && JPLM_BUILD_PATH=$(pwd)
cmake ..
make -j12
```  

Note the creation of a `JPLM_BUILD_PATH` variable. 
It is used to help pointing to the build path and will be used in other scripts. 

The number `12` with argument `-j` in the `make` command is the number of threads used for compilation. 
You can set this number considering the number of threads of your machine. 

> [!note]
> If you are using the private repository mirror, use `jpeg-plm` instead of `jpeg-pleno-refsw`. 
> The private mirror is used during the JPLM development. 


### External Library dependencies

JPLM depends of the external libraries mentioned in [NOTICES.md](NOTICES.md) file.
All required dependencies are resolved during the building stage. 

There is a light field visualization tool which is disabled by default, as it requires X11 libraries. 
The build of the light field visualization tool can be enabled by adding `-DVISUALIZATION_TOOL=ON` in `cmake` command, i.e.:

```bash
cmake -DVISUALIZATION_TOOL=ON ..
```  

However, the compilation will fail if X11 is not present in the system. 
To install X11 libraries (must run as sudo):

```bash
sudo apt install libx11-*
```  


### Testing instructions

Inside the build path, run:

```bash
ctest
```  
  
###  Other usefull commands

The following commands can be useful for checking whether buiding is successfull or for development purposes.

### Colorfull output

```bash
export GTEST_COLOR=1
```

### To show all tests

```bash
ctest --verbose
```

or the alternative on Windows Powershell

```powershell
Get-ChildItem "..\bin-debug\tests\" -Filter *_tests.exe | Foreach-Object { Start-Process -NoNewWindow -PassThru -Wait $_.Fullname -ArgumentList "../resources" }
```

### To run again only failed tests

```bash
ctest --verbose --rerun-failed
```

## Steps to Encode Light Field Data (Part 2)

> [!tip]
> A new major version (4.0) of the CTC for Light Field Coding is publicly available [here](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf).
> CTC v4.0 uses the [JPEG Pleno LFC Toolkit](https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools) to assist with file conversions and codec execution. 
> Its use is strongly encouraged.

> [!caution]
> The instructions below are provided for standalone JPLM execution and are **not aligned with CTC v4.0**.


Using the JPEG Pleno dataset as reference, the steps for encoding a light field consist of 
(1) adjust input views to a valid format name and with homogeneous luminance for all views, 
(2) convert views from PPM to PGX image format, and 
(3) run the encoder with the parameters.

The next sections show examples considering the `Bikes` dataset from `JPEG Pleno dataset`. 
It can be downloaded using the following commands:

```bash
RAW_PPM_PATH="${HOME}/RAW/PPM"
mkdir -p ${RAW_PPM_PATH}
wget http://plenodb.jpeg.org/lf/pleno_lf/Bikes.zip -O ${RAW_PPM_PATH}/Bikes.zip
unzip ${RAW_PPM_PATH}/Bikes.zip -d ${RAW_PPM_PATH}/
```

> [!note]
> For the above command to work, it is necessary to have a `RAW` directory. 
> The place where the `RAW` directory is created is irrelevant, but note that the correct path must be used in each command. 

You can check wheter the download was sucessfull (i.e., the downloaded files were not corrupted) using the commands below:

```bash
RAW_PPM_PATH="${HOME}/RAW/PPM"
cd ${RAW_PPM_PATH}/Bikes
sha1sum -c ../I01_Bikes_SHA1_checksums.txt && echo "All ppm files match the expected checksum"
```

If the checksums match, you will see the message `All ppm files match the expected checksum`. 
Otherwise, the message will not be showed and the `sha1sum` will issue a warning. 
For instance, if one file is corruped, the tool will output `sha1sum: WARNING: 1 computed checksum did NOT match`. 
If this is the case, try to download the zip file again. 


### Shift Input Views Filenames and Adjust Brightness for Lenslets 13x13

If the encoded light field is of a 'lenslet' type of JPEG Pleno database, the views must be renamed to start at 000_000. 
The border views of 'lenslet' datasets must to be brighten because they are too dark. 
The dataset can be prepared for encoding via `bin/utils/lenslet_13x13_shifter` tool. 

Example:

```bash
RAW_PPM_PATH="${HOME}/RAW/PPM"
ORIGINALS_INPUT_PATH="${RAW_PPM_PATH}/Bikes/"
RAW_BIKES_SHIFTED_PPM_PATH="${RAW_PPM_PATH}/Bikes_shifted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${RAW_BIKES_SHIFTED_PPM_PATH}
${JPLM_BINS}/utils/lenslet_13x13_shifter -i ${ORIGINALS_INPUT_PATH}       \
                                         -o ${RAW_BIKES_SHIFTED_PPM_PATH} \
                                         -d encode
```

### Convert Views to PGX Image Format

Example:

```bash
RAW_PPM_PATH="${HOME}/RAW/PPM"
RAW_PGX_PATH="${HOME}/RAW/PGX"
RAW_BIKES_SHIFTED_PPM_PATH="${RAW_PPM_PATH}/Bikes_shifted/"
RAW_BIKES_SHIFTED_PGX_PATH="${RAW_PGX_PATH}/Bikes_shifted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${RAW_BIKES_SHIFTED_PGX_PATH}
for i in ${RAW_BIKES_SHIFTED_PPM_PATH}/*;
do
  ${JPLM_BINS}/utils/convert_ppm_to_pgx -i $i -o ${RAW_BIKES_SHIFTED_PGX_PATH};
done
``` 

### Run the Encoder

Example:

```bash
RAW_PGX_PATH="${HOME}/RAW/PGX"
RAW_BIKES_SHIFTED_PGX_PATH="${RAW_PGX_PATH}/Bikes_shifted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"
OUTPUT_JPL_FILE="${HOME}/jpeg_pleno/encoded/Bikes.jpl"

mkdir -p $(dirname ${OUTPUT_JPL_FILE})
${JPLM_BINS}/jpl-encoder-bin --show-progress-bar --show-runtime-statistics --part 2  \
    --type 0 --enum-cs YCbCr_2 -u 625 -v 434 -t 13 -s 13 -nc 3 --show-error-estimate \
    --border_policy 1 --lambda 10000 --transform_size_maximum_inter_view_vertical 13 \
    --transform_size_maximum_inter_view_horizontal 13                                \
    --transform_size_maximum_intra_view_vertical 31                                  \
    --transform_size_maximum_intra_view_horizontal 31                                \
    --transform_size_minimum_inter_view_vertical 13                                  \
    --transform_size_minimum_inter_view_horizontal 13                                \
    --transform_size_minimum_intra_view_vertical 4                                   \
    --transform_size_minimum_intra_view_horizontal 4                                 \
    --input ${RAW_BIKES_SHIFTED_PGX_PATH} --output ${OUTPUT_JPL_FILE}
```


## Steps to Decode a JPL file

Example:

```bash
INPUT_JPL_FILE="${HOME}/jpeg_pleno/encoded/Bikes.jpl"
DECODED_PATH="${HOME}/jpeg_pleno/decoded"
DECODED_PGX_SHIFTED="${DECODED_PATH}/PGX/Bikes_shifted"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${DECODED_PGX_SHIFTED}
${JPLM_BINS}/jpl-decoder-bin --show-progress-bar --input ${INPUT_JPL_FILE} --output ${DECODED_PGX_SHIFTED}
```  


### Convert Decoded Views from PGX Image Format back to PPM

Example:

```bash
DECODED_PATH="${HOME}/jpeg_pleno/decoded"
DECODED_PGX_SHIFTED="${DECODED_PATH}/PGX/Bikes_shifted"
DECODED_PPM_SHIFTED="${DECODED_PATH}/PPM/Bikes_shifted"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"  

mkdir -p ${DECODED_PPM_SHIFTED}
for i in ${DECODED_PGX_SHIFTED}/0/*;
do  
  current_view_filename=$(echo "$(basename $i .pgx).ppm")
  ${JPLM_BINS}/utils/convert_pgx_to_ppm --input ${DECODED_PGX_SHIFTED} --output ${DECODED_PPM_SHIFTED}/${current_view_filename}
done
``` 

### Shift Back the Decoded Views Filenames and Adjust Brightness for Lenslets 13x13


If the decoded light field was of a 'lenslet' type of JPEG Pleno database, the views must be renamed before compared to the originals. 
Also, the border views of 'lenslet' datasets would be darkenet to match the originals. 
Such adjustments can be done using the `bin/utils/lenslet_13x13_shifter` tool. 

Example:

```bash
DECODED_PATH="${HOME}/jpeg_pleno/decoded"
DECODED_PPM_SHIFTED="${DECODED_PATH}/PPM/Bikes_shifted"
DECODED_PPM_PATH="${DECODED_PATH}/PPM/Bikes"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${DECODED_PPM_PATH}
${JPLM_BINS}/utils/lenslet_13x13_shifter --verbose -i ${DECODED_PPM_SHIFTED}/ -o ${DECODED_PPM_PATH}/ -d decode
```


## Architecture overview

![jplm-modules-architecture.png](doc/diagrams/jplm-modules-architecture.png "JPLM Architecture")


## Directory layout
The directories and modules are organized similarly to the architecture.
See [docs/diagrams/PacketDiagram.pdf](docs/diagrams/PacketDiagram.pdf) for more details.

```text
.
├── bin
│   ├── tests
│   └── utils
├── build
├── cfg
│   └── part2
│       └── 4DTransformMode
│           ├── Bikes
│           ├── Common
│           ├── Danger_de_Mort
│           ├── Fountain_Vincent2
│           ├── greek
│           ├── poznanlab1_TAU
│           ├── set2
│           ├── sideboard
│           ├── Stone_Pillars_Outside
│           └── tarot
├── cmake
├── doc
│   ├── diagrams
│   │   ├── box
│   │   ├── icon
│   │   └── tikz
│   │       └── output
│   └── python
├── resources
│   ├── boxes
│   │   └── invalid
│   ├── markers
│   ├── pgx_tests
│   ├── pixmap_exceptions
│   │   └── not_regular_file
│   ├── rgb_pattern
│   ├── small_greek_pgx_10bits
│   └── small_greek_ppm_10bits
└── source
    ├── App
    │   ├── Common
    │   │   └── Configuration
    │   ├── Decoder
    │   │   └── Configuration
    │   ├── Encoder
    │   │   └── Configuration
    │   └── Utils
    ├── Lib
    │   ├── Common
    │   │   ├── Boxes
    │   │   │   └── Generic
    │   │   ├── Decoder
    │   │   │   └── Boxes
    │   │   └── Encoder
    │   ├── Part1
    │   │   ├── Common
    │   │   │   └── Boxes
    │   │   └── Decoder
    │   │       └── Boxes
    │   ├── Part2
    │   │   ├── Common
    │   │   │   ├── Boxes
    │   │   │   └── TransformMode
    │   │   ├── Decoder
    │   │   │   ├── Boxes
    │   │   │   ├── PredictionMode
    │   │   │   └── TransformMode
    │   │   └── Encoder
    │   │       ├── PredictionMode
    │   │       └── TransformMode
    │   └── Utils
    │       ├── BasicConfiguration
    │       ├── Image
    │       ├── Stats
    │       └── Stream
    └── Tests
```

The above directories highlighted in *italic* are created after the building process.

##  Citation

If you use this code for your research, please cite the following paper:

```bibtex
@inproceedings{plenoConformanceAndReferenceSW2020,
  author = {Cristian Perra and Pedro Garcia Freitas and Ismael Seidel and Peter Schelkens},
  title = {{An overview of the emerging JPEG Pleno standard, conformance testing and reference software}},
  volume = {11353},
  booktitle = {Optics, Photonics and Digital Technologies for Imaging Applications VI},
  editor = {Peter Schelkens and Tomasz Kozacki},
  organization = {International Society for Optics and Photonics},
  publisher = {SPIE},
  pages = {207 -- 219},
  keywords = {JPEG Pleno, Conformance testing, Reference software, Compression, Standard, Light field, Point cloud, Holography},
  year = {2020},
  doi = {10.1117/12.2555841},
  URL = {https://doi.org/10.1117/12.2555841}
}
```

Starting in v3.0.0, JPLM supports threads in 4DTM. 
In case you use the parallel version, also cite the following paper:

```bibtex
@article{parallelJPLM2026,
  author={André Filipe da Silva Fernandes and Ismael Seidel and Leonardo de Sousa Marques and Arthur Scarpatto Rodrigues and José Luís Güntzel},
  journal={IEEE Transactions on Circuits and Systems I: Regular Papers}, 
  title={A Parallel JPEG Pleno Baseline Block-Based Profile Light Field Codec Using OpenMP}, 
  year={2026},
  volume={73},
  number={3},
  pages={1565-1578},
  keywords={Transform coding;Encoding;Decoding;Codecs;Transforms;Standards;Parallel processing;Software;Light fields;Visualization;Light field coding;4D transform;OpenMP;JPEG Pleno;speedup},
  doi={10.1109/TCSI.2025.3613249}
}
```

##  Contributing 

Bug fixes, improvements, and more contributions are welcome. Information on how to get started can be found at [CONTRIBUTING.md](CONTRIBUTING.md).

# Known issues and limitations 

Initially, only Lightfield images are supported in JPLM (JPEG Pleno Model).
Also, only the 4D Transform Mode is fully implemented. 


[badge-license]: https://img.shields.io/badge/license-BSD--3--Clause-blue.svg "BSD 3-clause license"
[link-license]: LICENSE.md "BSD 3-clause license"
