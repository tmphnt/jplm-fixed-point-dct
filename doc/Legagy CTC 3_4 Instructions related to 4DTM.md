# Executing the Common Test Conditions using JPLM for JPEG Pleno Part 2 (4DTM)

> [!caution]
> A new major version of the CTC for Light field coding was finalized ([v4.0 available here](https://ds.jpeg.org/documents/jpegpleno/wg1n101539-112-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v4_0.pdf)).
> This document is kept in the repository as a legacy piece of documentation. 
> Most of the configuration files mentioned in this document were removed in JPLM v3.0.0.

[TOC]

This document describes how to execute the Common Test Conditions (CTC) for Light field coding using JPLM with 4D Transform Mode (4DTM).

> [!tip]
> Some of the scripts in this document will use the variable `JPLM_BUILD_PATH`, which shall point to the build path inside the cloned repository. 
> It is explained in the `Build instructions` section of the main README file. 
> Part of the instructions in this document are also present in the main README file. 


> [!note]
> Currently, JPLM only supports the Baseline Block-Based Profile (BBBP), i.e., the 4DTM.



## Common Test Conditions (CTC) for Light field coding

The lattest version of the common test conditions for Light field coding is available [here](https://ds.jpeg.org/documents/jpegpleno/wg1n100556-100-PCQ-Common_Test_Conditions_for_JPEG_Pleno_Light_Field_Coding_v3_4.pdf). 

Fernando Pereira et al. *Common Test Conditions for JPEG Pleno Light Field Coding v3.4*. Document ISO /IEC JTC 1/SC 29 /WG 1 N100556. Covilhã, Portugal: ISO/IEC JTC 1/SC 29/WG 1(& ITU-T SG16), 2023.


> [!caution]
> A new major version of the CTC for Light field coding is being developed. 
> Part of the effort for such update is kept in this repository. 
> One such update is regarding the size of the lenslet light fields, which will be updated to 11x11 instead of 13x13. 
> In this case, the configuration files provided in v2.0.0 are already considering the 11x11 sized lenslet light fields. 
> Along with the new CTC version, a CTC Toolkit written in python will be provided to help running the CTCs. 


## CTC data

The data currently used to run the CTC using JPLM is available for download [here](https://plenodb.jpeg.org/lf/pleno_lf).

Note that there is some pre-processing that one needs to perform over the downloaded dataset before using it with JPLM. A future version of the CTC may address that to make it more simple, such as providing the pre-processed files. However, currently the execution flow is illustrated below: 

![Pre-processing steps for using the CTC datasets with JPLM](./diagrams/ctc_data.svg)

> [!note]
> The JPLM itself (`jpl-encoder-bin` and `jpl-decoder-bin`) does not perform any pre- or post-processing. Nevertheless, we provided additional executables that may be used for these tasks. More details on the steps "[Adjust for Set 2](#adjust-for-set-2)" and "[Adjust for lenslets](#adjust-for-lenslets-13x13)" will be presented below. 

It is possible to download the datasets using `wget` tool. For instance, to download the `Bikes` dataset to the `RAW` folder in the user's home: 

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
cd ${RAW_PPM_PATH}/Bikes
sha1sum -c ../I01_Bikes_SHA1_checksums.txt && echo "All ppm files match the expected checksum"
```


## Pre-processing steps

JPLM supports only PGX file format as input to be independent of colour spaces. 
Thus, there is one mandatory pre-processing step to convert the LF data from PPM to PGX.
Besides the file format, the provided PPM to PGX conversion tool also performs a colour conversion from RGB (in the PPM format) to BT.601 with full dynamic range. 
This is the same colour space transform adopted in the Verification Model used to standardize the 4DTM. 

Also, there are two other possible pre-processing steps for which there are util tools:

1) Filename adjustments in the case of set 2 and lenslets;
2) Colour brightness adjustment in the case of lenslets.

Both of these two pre-processing steps are done before the PPM to PGX conversion. 

### Adjust for Set 2

- From the CTC:
  - “[...], the selected Set2 light field image has been subsampled in terms of views and each view cropped in terms of spatial resolution to 1920×1080; this light field is referred as Set2 2K sub.”

  - 101×21 views in the full version and 33×11 in the view subsampled version.

The data provided for download in the case of Set2 2K sub kept the original view names. 
As it is a subsampled version, the horizontal step and vertical step in the file names are `3` and `2`, respectivelly. 
Moreover, the initial view is the one at `002_000`. Thus, the Set 2 2K sub LF has the following PPM file names: 

| | | | | |
|:--------:|:--------:|:---------:|:--------:|:--------:|
|  002_000 |  005_000 |  $\dots$  |  095_000 |  098_000 |
|  002_002 |  005_002 |  $\dots$  |  095_002 |  098_002 |
| $\vdots$ | $\vdots$ | $\ddots$  | $\vdots$ | $\vdots$ |
|  002_018 |  005_018 |  $\dots$  |  095_018 |  098_018 |
|  002_020 |  005_020 |  $\dots$  |  095_020 |  098_020 |

However, given that the file names are not something encoded in the jpl bitstream, the JPLM encoder expects that every LF begins with view `000_000` and the horizontal and vertical steps are always `1`. 
This ensures that the same names are used both in the input (for the encoder) as well as in the output (from the decoder).
Therefore, the Set 2 2K sub views should be renamed as follows:

| | | | | |
|:--------:|:--------:|:---------:|:--------:|:--------:|
|  000_000 |  001_000 |  $\dots$  |  031_000 |  032_000 |
|  000_001 |  001_001 |  $\dots$  |  031_001 |  032_001 |
| $\vdots$ | $\vdots$ | $\ddots$  | $\vdots$ | $\vdots$ |
|  000_009 |  001_009 |  $\dots$  |  031_009 |  032_009 |
|  000_010 |  001_010 |  $\dots$  |  031_010 |  032_010 |

For this specific demand, there is an executable at the util binaries folder called `lightfield_coordinate_shift`. 

The following snippet shows how one may use the coordinate shift tool:

```bash 
RAW_PPM_PATH="${HOME}/RAW/PPM"
ORIGINALS_INPUT_PATH="${RAW_PPM_PATH}/set2/"
RAW_SET2_ADJUSTED_PPM_PATH="${RAW_PPM_PATH}/set2_ajusted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${RAW_SET2_ADJUSTED_PPM_PATH}
${JPLM_BINS}/utils/lightfield_coordinate_shift                \
                    --input ${ORIGINALS_INPUT_PATH}           \
                    --output ${RAW_SET2_ADJUSTED_PPM_PATH}    \
                    --input_initial_t 0 --input_initial_s 2   \ 
                    --output_initial_t 0 --output_initial_s 0 \
                    --input_step_t 2 --input_step_s 3 
```

> [!tip]
> In several command examples we create directories using `mkdir`. 
> This is only required when the directory does not exist.
> However, there is no problem in executing the command if the path already exists. 

To facilitate, the JPLM repository contains a JSON configuration file for the execution of the set 2 ajustment. 
Therefore, one simpler alternative to the set 2 adjustment is given in the example below: 

```bash 
RAW_PPM_PATH="${HOME}/RAW/PPM"
ORIGINALS_INPUT_PATH="${RAW_PPM_PATH}/set2/"
RAW_SET2_ADJUSTED_PPM_PATH="${RAW_PPM_PATH}/set2_ajusted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"

mkdir -p ${RAW_SET2_ADJUSTED_PPM_PATH}
${JPLM_BINS}/utils/lightfield_coordinate_shift                            \
                    --input ${ORIGINALS_INPUT_PATH}                       \
                    --output ${RAW_SET2_ADJUSTED_PPM_PATH}                \
                    -c ${JPLM_BINS}/../cfg/part2/example_shift_set_2.json
```

This tool can be used to adjust any input light field with PPM files (that follows the expected naming files) to the format adopted in JPLM. 

### Adjust for lenslets 13x13

If the encoded light field is of a `lenslet` type of JPEG Pleno database, the views must be renamed to start at `000_000`. 
The border views of `lenslet` datasets must to be brighten because they are too dark. 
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

### Convert PPM to PGX

The PPM to PGX tool will convert the file format and also change the colour space from RGB to BT.601 with full dynamic range. 
The provided util tool operates in a view by view basis. 
Therefore, it is necessary to iterate over all the views to perform the conversion. 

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

> [!note]
> Conversion from RGB PPM to colour spaces are supported. 
> Run `${JPLM_BINS}/utils/convert_ppm_to_pgx -h`to know more. 
> Also, the CTC v3.4 does not specify which colour space must be adopted when coding. 
> The default is BT.601 full range as it is the same that was adopted in the VM 2.1 software. 
> However, for the new version of CTC, BT.709-6 full range will be adopted. 


## Running the JPLM Encoder

There are two methods to pass parameters to the JPLM encoder (`jpl-encoder-bin`):

1) Via Command Line Interface (CLI); and
2) Via JSON configuration files. 

Both methods can be combined, so it is possible to use JSON configuration files and overwrite some of its parameters using the CLI. 

To obtain a complete list of parameters, run:

```bash
JPLM_BINS="/home/jpeg-pleno/jpeg-pleno-refsw/bin"

${JPLM_BINS}/jpl-encoder-bin --help
```

### Using the CLI

Example:

```bash
RAW_PGX_PATH="${HOME}/RAW/PGX"
RAW_BIKES_SHIFTED_PGX_PATH="${RAW_PGX_PATH}/Bikes_shifted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"
OUTPUT_JPL_FILE="${HOME}/jpeg_pleno/encoded/Bikes_75.jpl"

mkdir -p $(dirname ${OUTPUT_JPL_FILE})
${JPLM_BINS}/jpl-encoder-bin --part 2 --type 0                      \
                  --enum-cs YCbCr_2 --border_policy 1               \
                  -u 625 -v 434 -t 13 -s 13 -nc 3                   \
                  --transform_size_maximum_inter_view_vertical 13   \
                  --transform_size_maximum_inter_view_horizontal 13 \
                  --transform_size_maximum_intra_view_vertical 31   \
                  --transform_size_maximum_intra_view_horizontal 31 \
                  --transform_size_minimum_inter_view_vertical 13   \
                  --transform_size_minimum_inter_view_horizontal 13 \
                  --transform_size_minimum_intra_view_vertical 4    \
                  --transform_size_minimum_intra_view_horizontal 4  \
                  --lambda 269.397                                  \
                  -i ${RAW_BIKES_SHIFTED_PGX_PATH}                  \
                  -o ${OUTPUT_JPL_FILE}
```

Some useful CLI flags are:

```bash
--show-progress-bar --show-runtime-statistics --show-error-estimate
```

### Using the provided JSON configuration files

> [!caution]
> As explained in the [CTC introduction](#common-test-conditions-ctc-for-light-field-coding), a new major version of the CTC for Light field coding is being developed.
> Therefore, the provided JSON configuration files for the lenslets are not compatible with the CTC v3.4. 
> They can be used as reference to create configuration files for the 13x13 lenslet light fields. 
> Also, the available configuration files are considering input PGX views in BT.709-6 full range colour space, while the [instructions provided so far](#convert-ppm-to-pgx) generated BT.601 full range PGX files. 


```bash
RAW_PGX_PATH="${HOME}/RAW/PGX"
RAW_BIKES_SHIFTED_PGX_PATH="${RAW_PGX_PATH}/Bikes_shifted/"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin"
CFG_PATH="${JPLM_BINS}/../cfg/part2/4DTransformMode"
OUTPUT_JPL_FILE="${HOME}/jpeg_pleno/encoded/Bikes_75.jpl"

mkdir -p $(dirname ${OUTPUT_JPL_FILE})
${JPLM_BINS}/jpl-encoder-bin                         \
                  -c ${CFG_PATH}/Bikes/Bikes_75.json \
                  -i ${RAW_BIKES_SHIFTED_PGX_PATH}   \
                  -o ${OUTPUT_JPL_FILE}
 ```

This example will encode the exactly same `${OUTPUT_JPL_FILE}` as the previous one. 

Also, you can include the following useful CLI flags:

```bash
--show-progress-bar --show-runtime-statistics --show-error-estimate
```

> [!important]
> While `--show-error-estimate` is useful for a fast impression on the RD results, they are not accurate as they rely on the SSE estimates from encoding. 
> To know more, run `${JPLM_BINS}/jpl-encoder-bin -h`. 
> The proper quality metrics must be obtained after decoding the light fields and comparing the decoded views to the original ones. 


### Organization of the JSON configuration files


The JSON configuration files are organized considering common configurations and specific target bpp configurations.
Each of the target bitrates specified by the CTC can be achieved by combining one of the common JSON configuration with an specific bitrate configuration.
Note that the specific bitrate configuration file already includes a reference to the common one, so only the specific can be used. 
The following table shows the common and specific configuration for each of the target bpps from the CTC:


| Light field name | Target Bitrate (bpp) | Common JSON | Specific JSON |
|:----------------:|:--------------------:|:-----------:|:-------------:|
|  Bikes |  0.75  |  Common/lenslet11x11.json  |  Bikes/Bikes_75.json |
|        |  0.1   |  Common/lenslet11x11.json  |  Bikes/Bikes_1.json |
|        |  0.02  |  Common/lenslet11x11.json  |  Bikes/Bikes_02.json |
|        |  0.005 |  Common/lenslet11x11.json  |  Bikes/Bikes_005.json |
|  Danger_de_Mort |  0.75  |  Common/lenslet11x11.json  |  Danger_de_Mort/Danger_de_Mort_75.json |
|        |  0.1   |  Common/lenslet11x11.json  |  Danger_de_Mort/Danger_de_Mort_1.json |
|        |  0.02  |  Common/lenslet11x11.json  |  Danger_de_Mort/Danger_de_Mort_02.json |
|        |  0.005 |  Common/lenslet11x11.json  |  Danger_de_Mort/Danger_de_Mort_005.json |
|  Fountain_Vincent2 |  0.75  |  Common/lenslet11x11.json  |  Fountain_Vincent2/Fountain_Vincent2_75.json |
|        |  0.1   |  Common/lenslet11x11.json  |  Fountain_Vincent2/Fountain_Vincent2_1.json |
|        |  0.02  |  Common/lenslet11x11.json  |  Fountain_Vincent2/Fountain_Vincent2_02.json |
|        |  0.005 |  Common/lenslet11x11.json  |  Fountain_Vincent2/Fountain_Vincent2_005.json |
|  Stone_Pillars_Outside |  0.75  |  Common/lenslet11x11.json  |  Stone_Pillars_Outside/Stone_Pillars_Outside_75.json |
|        |  0.1   |  Common/lenslet11x11.json  |  Stone_Pillars_Outside/Stone_Pillars_Outside_1.json |
|        |  0.02  |  Common/lenslet11x11.json  |  Stone_Pillars_Outside/Stone_Pillars_Outside_02.json |
|        |  0.005 |  Common/lenslet11x11.json  |  Stone_Pillars_Outside/Stone_Pillars_Outside_005.json |
|  greek |  0.75  |  Common/synthetic.json  |  greek/greek_75.json |
|        |  0.1   |  Common/synthetic.json  |  greek/greek_1.json |
|        |  0.02  |  Common/synthetic.json  |  greek/greek_02.json |
|        |  0.005 |  Common/synthetic.json  |  greek/greek_005.json |
|  sideboard |  0.75  |  Common/synthetic.json  |  sideboard/sideboard_75.json |
|        |  0.1   |  Common/synthetic.json  |  sideboard/sideboard_1.json |
|        |  0.02  |  Common/synthetic.json  |  sideboard/sideboard_02.json |
|        |  0.005 |  Common/synthetic.json  |  sideboard/sideboard_005.json |
|  tarot |  0.75  |  Common/tarot.json  |  tarot/tarot_75.json |
|        |  0.1   |  Common/tarot.json  |  tarot/tarot_1.json |
|        |  0.02  |  Common/tarot.json  |  tarot/tarot_02.json |
|        |  0.005 |  Common/tarot.json  |  tarot/tarot_005.json |
|  poznanlab1_TAU |  0.75  |  Common/poznanlab1_TAU.json  |  poznanlab1_TAU/poznanlab1_TAU_75.json |
|        |  0.1   |  Common/poznanlab1_TAU.json  |  poznanlab1_TAU/poznanlab1_TAU_1.json |
|        |  0.02  |  Common/poznanlab1_TAU.json  |  poznanlab1_TAU/poznanlab1_TAU_02.json |
|        |  0.005 |  Common/poznanlab1_TAU.json  |  poznanlab1_TAU/poznanlab1_TAU_005.json |
|        |  0.001 |  Common/poznanlab1_TAU.json  |  poznanlab1_TAU/poznanlab1_TAU_001.json |
|  set2 |  0.75  |  Common/set2.json  |  set2/set2_75.json |
|        |  0.1   |  Common/set2.json  |  set2/set2_1.json |
|        |  0.02  |  Common/set2.json  |  set2/set2_02.json |
|        |  0.005 |  Common/set2.json  |  set2/set2_005.json |
|        |  0.001 |  Common/set2.json  |  set2/set2_001.json |


> [!note]
> The provided bitrate specific JSON configuration files will only achieve the desired bitrate if the related common JSON configuration file is used and the correct input lightfield is provided to the JPLM. 
> If any of the parameters from the common JSON configuration file is overwritten, either in the JSON or via CLI, or a wrong LF is set as the input, there is no guarantee on the bitrate of the encoded `.jpl` file. 


> [!important]
> While the provided configuration files are functional, they may change prior to the final definition of the new version of the CTC. 


## Running the JPLM Decoder

To decode a `.jpl` file using JPLM, it is simple:

```bash
INPUT_JPL_FILE="${HOME}/jpeg_pleno/encoded/Bikes_75.jpl"
DECODED_PATH="${HOME}/jpeg_pleno/decoded"
DECODED_PGX_SHIFTED="${DECODED_PATH}/PGX/Bikes_shifted"
JPLM_BINS="${JPLM_BUILD_PATH}/../bin" 

mkdir -p ${DECODED_PGX_SHIFTED}
${JPLM_BINS}/jpl-decoder-bin --input ${INPUT_JPL_FILE} --output ${DECODED_PGX_SHIFTED}
```  

The decoded PGX files will be available at the defined `${DECODED_PGX_SHIFTED}`. 

> [!tip]
> It is possible to show an status bar using option `--show-progress-bar`.


### Converting the views back to PPM

If, for any reason, you want to obtain the decoded PPM files (in RGB, assuming that you used the YCbCr_2 enum_cs option in the encoder), you can run the following:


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