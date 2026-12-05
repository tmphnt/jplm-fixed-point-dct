# Fixed-point 4D DCT in the JPLM: how to run the tests

Final project of INE410141 Video Coding (UFSC). This repository is the JPLM
(reference software of JPEG Pleno Light Field, Part 2, 4D Transform Mode) with:

- the **fixed-point 4D DCT in the encoder**, for blocks of any size (the target is the fixed
  8×8×8×8 block, but it also works with the variable blocks of the CTC), chosen in the configuration
  of the encoder: `"fixed_point_fractional_bits": F` in the JSON (or `--fixed_point_fractional_bits F`).
  `F = 0`, the default, is the original floating point. **The decoder stays in floating point**:
  it is the standard decoder, so any difference comes only from the encoder;
- this folder, `videocoding/`, with what is needed to measure the effect of this.

## What is compared

| Configuration | Blocks | Borders | DCT |
|---|---|---|---|
| **A** | the ones of the CTC: variable (intra-view 31×25 down to 4×4) | as in the CTC | `double` |
| **B** | fixed 8×8×8×8 (maximum = minimum = 8) | padding (`border_policy 0`) | `double` |
| **B(F)** | like B | like B | fixed point with F fractional bits in the encoder; decoder in `double` |
| **A(F)** | like A | like A | like B(F) |

With the light field cropped to 8×8 views, A, B, B(F) and A(F) become **A'**, **B'**, **B'(F)** and **A'(F)**.
B(F) vs. B measures the cost of the fixed point with the 8×8×8×8 block; A(F) vs. A, with the blocks of the CTC.

In the files and in the toolkit, B(F) is called `C<F>` (for example `jplm_C8`, an old name that stayed) and A(F) is called `AF<F>` (for example `jplm_AF8`).
All of them use the λ of the CTC for each target rate.

## Requirements

- Docker;
- Python 3.9 or newer (only the standard library);
- ~10 GB of free space per light field.

## How to run

```sh
python3 videocoding/run.py setup                     # once: Docker image with the toolkit and the compilers

python3 videocoding/run.py stage1 --lf Bikes         # crop of 8×8 views: B' vs. A'  (effect of the blocks only)
python3 videocoding/run.py stage2 --lf Bikes         # full LF, padding to 16×16 views: B vs. A
python3 videocoding/run.py stage3 --lf Bikes --F 8   # fixed point: B(8) vs. B  (accepts several: --F 3 4 8)
python3 videocoding/run.py stage3 --lf Bikes --F 8 --crop   # fixed point without padding: B'(8) vs. B'
python3 videocoding/run.py stage4 --lf Bikes --F 8   # fixed point with the blocks of the CTC: A(8) vs. A
python3 videocoding/run.py stage4 --lf Bikes --F 8 --crop   # the same on the crop: A'(8) vs. A'
```

With and without `--crop`, stages 3 and 4 separate the cost of the fixed point from the effect of the padding
and of the number of views.

Each stage prints, for the 5 target rates, the obtained rate (bpp), the PSNR-YUV and the BD-rate.
The plots and tables are saved in `videocoding/work/ce/results/<stage>/`.

A stage does not redo what already exists: stage 3 reuses the B of stage 2, and stage 4 reuses the A.
To encode again, use `--force`.

**Light fields:** `Bikes`, `Danger_de_Mort`, `Fountain_Vincent2`, `Stone_Pillars_Outside`
(lenslets) and `greek`, `sideboard` (synthetic). The toolkit downloads the original from the JPEG Pleno database
the first time. If you already have the zip, copy it to `videocoding/work/raw/PPM/<LF>.zip`.

**The tested code is the one of the current commit of the branch:** each stage clones this repository into
`work/ce/codecs/` and builds it there. Uncommitted changes are not included.

## What each stage does, in order

1. **Prepares the light field** (only the first time).
   - Crop: `scripts/lf_crop.py` takes 8×8 views and crops each view at its top-left corner.
     Lenslets: views 3 to 10, 432×624. Synthetic: views 0 to 7, 512×512.
     The sizes are multiples of 8, so there are no borders.
   - The toolkit converts the PPM files into YUV and PGX (`-convert`), like in the CTC.
2. **Generates the configurations** (`run.py`, `jplm_configs`): the JSON files of the JPLM for each rate, from the ones of the
   CTC (`cfg/part2/4DTransformMode/`). It keeps the λ and only changes the block sizes (B) and F (B(F), A(F)).
3. **Encodes, decodes and measures** with the toolkit (`-codecs -metrics`). One build is used
   for all configurations: A, B, B(F) and A(F) only differ in the JSON of the encoder.
4. **RD curves and BD-rate** with the toolkit (`-rd-plots`), against the anchor of the stage (A or B).

## Where everything is

| Path | What it is |
|---|---|
| `source/Lib/Part2/Common/TransformMode/FixedPointDCT4D.{h,cpp}` | The fixed-point 4D DCT |
| `source/Lib/Part2/Common/TransformMode/DCT4DBlock.cpp` | Where the forward DCT uses it when `F > 0` (with the weights of each block size) |
| `source/App/Encoder/Configuration/JPLMAppEncoderConfigurationLightField4DTransformMode.cpp` | The `fixed_point_fractional_bits` option of the encoder |
| `source/Lib/Part2/Encoder/TransformMode/TransformPartition.{h,cpp}` | How F gets to the DCT |
| `videocoding/run.py` | This script: the stages |
| `videocoding/example/` | A configuration B (Bikes, 0.015 bpp, 8×8×8×8 block) to use the encoder directly (see the main README) |
| `videocoding/scripts/` | `lf_crop.py` (crop), `lf_mosaic.py` (mosaic of the views, to check them), `pgx_psnr.py` (PSNR between two PGX folders) |
| `videocoding/lfc-toolkit/` | The LFC toolkit, which runs the tests like in the CTC |

## Credits

- **JPLM:** JPEG Pleno Light Field Reference Software (ISO/IEC JTC 1/SC 29/WG 1), version v3.0.0-m112.
- **Padding patch:** `jplm_tcc.patch` (repository `fillipimangrich/tcc-files`), applied
  without changes. From that work, only the padding fix of `border_policy 0` is used.
- **LFC toolkit** (`videocoding/lfc-toolkit/`): copy of
  [jpeg-pleno-ctc-tools](https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools)
  (commit `22fe9ba`, BSD license, see `LICENSE.md` and `CONTRIBUTORS.md` inside it), with a
  change to run natively on arm64 (Apple Silicon) in a separate commit.
