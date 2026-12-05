# Changelog

## Version 3.0.0

- **Release date**: 2026-07-17
- **Tag name**: v3.0.0-m112
  - Release tag named considering the document [WG1 M109016](https://sd.iso.org/documents/open/6cf9a160-15b8-45f3-bbdd-ffb60cc5825e).

### TL;DR

- This version is adopted in the [Common Test Conditions (CTC) for Light Field Coding v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf).
- **Main achievement**: Parallel encoder and decoder.
- **Change**: <tt>max_biplane</tt> computation according to [ISO/IEC 21794-2](https://www.iso.org/standard/74532.html). 
- **Breaking change**: bit stuffing as defined in [ISO/IEC 21794-2 2ED](https://www.iso.org/standard/91406.html).
- **Bugfix**: corrected extra empty bytes in some 4D block flushes.

### Features

- The main feature of this release is the parallel implementation of both the encoder and decoder, as proposed in [this paper](https://ieeexplore.ieee.org/document/11217299) and document [WG1 M109017](https://sd.iso.org/documents/open/ba1f42ba-e86d-4176-84c6-b4f944dc24f3), and evaluated in document [WG1 M110013](https://sd.iso.org/documents/open/78769868-e6f1-4cec-8287-4cd53a81fd81).
  - This release focused on this and required significant work to ensure thread safety, correct codestream assembly, and deterministic output.
  - Added a new CLI/JSON parameter (`-threads, --number-of-threads`) to configure the number of threads at runtime.
  - Added a dedicated codestream code vector to hold independent codestream codes for each 4D block, enabling safe parallel execution.
  - Added automatic decision logic for whether to include PNT markers for parallel decoding (`auto_pnt`), exposed via CLI and JSON.
    - PNT is not required for parallel decoding when using the [ISO/IEC 21794-2 2ED](https://www.iso.org/standard/91406.html), as its entropy codec ensures the uniqueness of marker prefixes (0xFF). See more about the [`BIT_STUFFING_WG1M109068`](#bit-stuffing) CMake flag below. 
  - Parallel encoder and decoder are the default mode of operation when multiple threads are available.
- Added sample JSON configuration files for the new version of the [CTC v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf) in `cfg/part2/4DTransformMode`.
- Some specific features were added for the cases when JPLM is used as a library (mostly for the decoder part):
    - Added an option in the decoder configuration to skip saving views when finalizing (`-nosave`). 
    - Added a method in `JPLMLightFieldCodec` to release the light field, reducing memory footprint (avoiding a copy to the actual application).
    - Added an interface to `JPLFileParser` to expose filename and file size.
- Added an X11 JPL file visualizer based on the existing PGX file visualizer.
- Added an option to compute and report a lightfield-wise MD5 checksum of the input (`-inmd5`).
    - The reported checksum may differ from the ones computed by the [LFC Toolkit](https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools) and available in [CTC v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf). Therefore, the code may be updated in the future to match the LFC Toolkit implementation (which is dependent on view scanning order).
    - Reporting the input checksum adds to the execution time, as it is computed for the whole LF. Therefore, it is disabled by default.
- Added a new utility tool to retrieve information about a JPL file (`jplm_info`).
- Added JSON output capability to the quality metrics utility.
- Added PGM image reading support, including smooth handling of big/little endian representations.
    - Currently not used in 4DTM, but may be useful for implementing 4DPM in the future.

### Changes
    
- **Future Breaking change:** entropy codec with bit stuffing.
    - Added marker-aware ABAC entropy coding (CMake flag <a id="bit-stuffing">`BIT_STUFFING_WG1M109068`</a>): when 7 consecutive one-bits appear in the codestream, a stuffing zero is emitted to avoid generating the byte `0xFF` (the marker prefix), with the corresponding decoder-side handling.
    - Bit stuffing enables parallel decoding for any 4DTM bitstream, as the decoder can always segment the 4D blocks via their start-of-block (SOB) markers. 
    - **Note**: `BIT_STUFFING_WG1M109068` is currently opt-in and disabled by default. It is expected to become the default behaviour in a future release aligned with the second edition of [ISO/IEC 21794-2](https://www.iso.org/standard/91406.html). Enabling it now will produce codestreams that are **not compatible** with decoders from previous JPLM versions.
    - **Note 2**: `BIT_STUFFING_WG1M109068` shall be enabled when running the [CTC v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf). The [LFC Toolkit](https://gitlab.com/eclufsc/light-field-coding/jpeg-pleno-ctc-tools) enables that compilation flag when running the CTC. 
    - Considering the lenslets, it results in a 0.2% increase in BD-Rate (for all required metrics from [CTC v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf)). The complete results are in document [WG1 M109017](https://sd.iso.org/documents/open/ba1f42ba-e86d-4176-84c6-b4f944dc24f3).
- Adopted the implementation of `max_bitplane` according to [Part 2](https://www.iso.org/standard/74532.html).
    - Before this change, the `max_bitplane$^i$` fields of the light field configuration (LFC) marker segment were filled with a constant (30). Such a behaviour was inherited from the Verification Model (VM).
    - [ISO/IEC 21794-2](https://www.iso.org/standard/91406.html) specifies that such fields specifies that they shoud a value computed from the 4D block sizes and the number of bits per channel.
    - The current version follows the specification but allows the user to force maximum bit plane values using the flags `-maxbp` and `-fmaxbp` (these can be used to test alternative values as well as to reproduce the old behaviour). 
    - Considering the lenslets, following the spec results in about -0.35% improvements in BD-Rate. The complete results are in document [WG1 M112018](https://sd.iso.org/documents/open/ceaa314f-ba69-4685-8d0a-08b6701cbc8c).
- Improved progress monitoring:
    - Allows progress monitoring in multi-thread execution.
    - Allows progress monitoring independent of the console using an observer pattern.
- Included (untested) support for 8-bit light field content, extending beyond the original 10-bit-only implementation.
- Updated lambda values for all CTC light fields (Bikes, Danger de Mort, Fountain Vincent2, Stone Pillars Outside, Greek, Sideboard, Poznanlab1, Set2, Tarot) to consider BT.709 Full Range PGX input.
- Major code refactoring effort to reduce code duplication and to reorganize the compiled static libraries (also related to build).
  - Reorganized the encoder and decoder configuration class hierarchy, separating app-level configurations from library-level configurations.
  - Refactored `JPLMCodecFactory` into separate `JPLMEncoderFactory` and `JPLMDecoderFactory`, removing the cross-dependency between encoder and decoder.
  - Moved the hierarchical 4D encoder into `TransformPartition`, giving it proper ownership and reducing coupling with the light field encoder.
  - Introduced a `Partitioner` class to encapsulate partition size, position, and offset logic, reducing duplicated code in `TransformPartition`.
  - `TransformedBlock4D` now inherits from `Block4D`.
  - Replaced several raw pointers with `std::unique_ptr` throughout the codebase (*e.g.*, `mPartitionData`, block in `Hierarchical4DCodec`).
  - Refactored `Block4D` to use `std::vector` instead of directly managing raw pointers.
  - Removed the default constructor for `Block4D` to enforce proper initialization.
  - Replaced the `HEXADECATREE_LOOP` macro with a `for_each_hexadecatree_child` template function.
  - Renamed `segmentation` to `split` throughout `h4de` and related classes for consistency with the standard terminology.
  - Corrected `NUMBER_OF_PROBABILITY_MODELS` from 161 to 99, as defined in Part 2, and enforced uppercase naming as a constant.
  - Renamed `number_of_possible_4d_blocks` to `number_of_sobs` to align with the [TCAS paper](https://ieeexplore.ieee.org/document/11217299) terminology. 

### Bugfixes

- Corrected a bug that caused an empty byte to be emitted during the flush procedure of the entropy encoder.
    - More details are in document [WG1 M112018](https://sd.iso.org/documents/open/ceaa314f-ba69-4685-8d0a-08b6701cbc8c).
    - The correction improves the codec by about 0.03% in BDBR (based on PSNR$_\text{Y}$) for the lenslets dataset from the [CTC v4.0](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf).
- Corrected a memory leak in the 4D block structure (the effects were only apparent on the parallel version).

### Documentation

- Added a bibtex reference to the papers describing the parallel JPLM implementation.
- Added a mention and a public link to the new version of the [Common Test Conditions (CTC) for Light Field Coding](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf).
  - Updated the README of configuration files to also mention the CTC v4.0.
- Added a explicit mention in the README about the support for 4D Transform Mode only.

### Build
   
- Added a new build option related to the parallel implementation (`PARALLEL_JPLM`, defaults to `ON`).
- Added a new build option related to the bit stuffing procedure (`BIT_STUFFING_WG1M109068`, defaults to `OFF`).
    - Will default to `ON` once [ISO/IEC 21794-2 2ED](https://www.iso.org/standard/91406.html) is adopted.
- Static library reorganization according to the dependencies.
- The build generates two files that can be used to configure JPLM as a library in other projects using CMake: `JPLMConfig.cmake` and `JPLMExternal.cmake`. Further modifications are needed to make JPLM self-contained in terms of includes and to consider build and installation. 
- Updates to the CI/CD pipeline:
  - Adopted a new version of GCC (14.3). The Dockerfile reflects this change. 
  - Updated the GitLab registry Docker container with an image based on the new Dockerfile. The pipeline is set to use this new image. 
  - Included code coverage evaluation, allowing the repository to report the coverage in a badge.

## Version 2.0.1

- **Release date**: 2026-01-20
- **Tag name**: v2.0.1-m110
  - Release tag named considering the document [WG1 M109016](https://sd.iso.org/documents/open/6cf9a160-15b8-45f3-bbdd-ffb60cc5825e).

### Bugfixes

- Corrected a bug that may generate a lowerBitplane flag to be emitted before a zeroBlock flag in very rare cases during the hexadecatree optimization.
  - That bug depended on machine processor and compiler optimization.


## Version 2.0.0

- **Release date**: 2025-11-26
- **Tag name**: v2.0.0-m108
  - Release tag named considering the document [WG1 M109016](https://sd.iso.org/documents/open/6cf9a160-15b8-45f3-bbdd-ffb60cc5825e).

### Features

- Added sample JSON configuration files developed for core experiments (CEs) 12 to 16 (see in `cfg/part2/4DTransformMode`).
  - Considers the light fields from the [Common Test Conditions for Light Field Coding v3.4](https://ds.jpeg.org/documents/jpegpleno/wg1n100556-100-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v3_4.pdf), but changes the adopted sizes for lenslets from 13x13 to 11x11.
  - A new version of the CTC is under development at the time of this release, the configuration files are subject to change in the near future. 
  - Rate-Distortion curves are available for WG1 members in document [WG1 M107016](https://sd.iso.org/documents/open/8f29f745-cc8a-48bc-8827-6ad39b666c1d).
- Added the possibility of adding a path to a JSON configuration file inside another JSON configuration file using the key `"config"`.
  - This allows the composition of configuration files, as adopted in the provided examples.
- Added `Encoded rate (file)`, `Encoded rate (codestream)` and used `Lambda` value to the encoder terminal report. 
- Added new encoder CLI/JSON parameter (`-scc`) to pass scaling factor, related to the colour component scaling marker segment (SCC).
  - Rate-Distortion curves related to the use of `-scc` are reported in document [WG1 M105013](https://sd.iso.org/documents/open/66af75c5-382e-4acc-8bae-a5739c8fed47).
- Added new CLI/JSON encoder parameter (`-inmd5`) to compute and show a lightfield-wise MD5 checksum of the input.
- Added new CLI parameter to the `convert_ppm_to_pgx` and `convert_pgx_to_ppm` utils to pass the PGX colour space for the PPM &rarr; PGX &rarr; PPM conversions (`-cs,--pgx-colour-space`).
  - Options are: RGB (0), BT601 (1), BT709 (2), BT2020 (3), and YCoCg (4). (Default: BT601).
  - Only full range colour space conversion.

### Changes

- Corrected the interpretation of mantissa parsing from the codestream for colour component scaling marker segment (SCC) to be aligned with the standard (ISO/IEC 21794-2).
  - This changes the JPLM behaviour when dealing with SCC decoding.
- Changed the default values of maximum inter-view transform sizes from 13x13 to 11x11 to reflect the planned changes in the CTC. 
- Removed old 4D Prediction Mode (4DPM) configuration files as they are not used (4DPM is not yet supported in JPLM).

### Bugfixes

- Corrected a bug that added one extra byte at the end of the codestream due to an extra flush of the entropy encoder.
  - That bug was not affecting the decoder, which just ignored the extra information.


### Documentation

- Added detailed documentation on how to run the CTC and on how to use the provided configuration files (see in `doc/CTC_Part2_4DTM.md`).
- Improved source code documentation for some of the classes from `Lib/Utils/Image` and `Lib/Common/Boxes/Generic/ContiguousCodestreamCode`.
- Updated Doxygen's Doxyfile from v1.8.13 to v1.11.0.
- Updated the main `README.md` file so it is possible to run copied examples in the command line without first editing. 


### Build

- Included missing `inttypes` library dependencies that generated compiler errors in newer GCC versions (not detected in GCC 9.3).
- Updated version of `nlohmann/json` library from v3.7.3 to v3.11.2.
- Updated tag used for `ho-hashlibpp` library from v0.3 to master (corrections to the lib are only in the master branch).
- Adopted image with GCC v9.5 instead of v9.3 as temporary solution to run the pipeline until deciding on a new version.


## Version 1.0.0

- **Release date**: 2021-04-18 (under tag RC2.0)
- **Tag name**: v1.0.0-m091-p4ed1


### Initial release notes

- This release corresponds to version 1.0.0 of JPLM.
- This is the version contained in the first edition of [ISO/IEC 21794-4](https://www.iso.org/standard/74534.html).
- JPLM version approved in the 91st JPEG meeting.
- Release tag named considering the document [WG1 M109016](https://sd.iso.org/documents/open/6cf9a160-15b8-45f3-bbdd-ffb60cc5825e).