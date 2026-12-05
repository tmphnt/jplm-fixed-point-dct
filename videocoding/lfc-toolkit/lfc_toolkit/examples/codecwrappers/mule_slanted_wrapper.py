import json
import tempfile
import uuid
from pathlib import Path
from typing import Any, Dict, Optional, Union

from lfc_toolkit.src.codecwrappers.codec_wrapper import CodecWrapper
from lfc_toolkit.src.data_handlers.formatters import (
    get_bpp_str,
    get_formatted_filename_for_lf
)
from lfc_toolkit.src.data_handlers.lightfield import (
    EncodedLightField,
    RAW_RGB_PPM_LightField_Data,
    RAWLightFieldData
)

MULE_SLANTED_CONF_TEMPLATE = """
-u {u}
-v {v}

-s {s}
-t {t}

-min_s {min_s}
-min_t {min_t}

-max_slant {max_slant}
-min_slant_block_u {min_slant_u}
-min_slant_block_v {min_slant_v}

-lambda {lambda}
"""

MULE_SLANTED_ENCODER_TEMPLATE = """
-lf {input_lf}
-o {output}

-nv {nv}
-nh {nh}

-cf {config}
"""

MULE_SLANTED_DECODER_TEMPLATE = """
-lf {output_lf}
-i {input_lf}

-nv {nv}
-nh {nh}

-cf {config}
"""


class MuleSlantedWrapper(CodecWrapper):

    def __init__(
        self,
        codec: str,
        codec_path: Union[str, Path],
        json_configuration_path: Union[str, Path],
        results_path: Union[str, Path],
        encoded_extension: str = "comp",
        repository: Optional[str] = None,
        clear_log: bool = False,
        repetitions: int = 1,
        force_encoding: bool = False,
        num_cores: Optional[int] = None,
    ):

        super().__init__(
            codec=codec,
            codec_path=codec_path,
            results_path=results_path,
            clear_log=clear_log,
            repetitions=repetitions,
            encoded_extension=encoded_extension,
            force_encoding=force_encoding,
            num_cores=num_cores,
            repository=repository,
        )

        self.json_configuration_path = Path(
            json_configuration_path
        )

        self.encoder_path = (
            Path(self.codec_path)
            / "bin"
            / "encoder"
        )

        self.decoder_path = (
            Path(self.codec_path)
            / "bin"
            / "decoder"
        )

    def create_required_paths(
        self,
        raw_lightfield
    ):

        self.get_encoded_path(
            raw_lightfield
        ).mkdir(
            parents=True,
            exist_ok=True
        )

        self.get_logs_path(
            raw_lightfield
        ).mkdir(
            parents=True,
            exist_ok=True
        )

    def create_slanted_configuration(
        self,
        slanted_jplm_config_file: Path
    ) -> Path:

        config = self.get_slanted_configurations(
            slanted_jplm_config_file
        )

        conf = MULE_SLANTED_CONF_TEMPLATE.format(
            **config
        )

        temp_dir = (
            Path(tempfile.gettempdir())
            / "jpeg-pleno-ctc"
        )

        temp_dir.mkdir(
            parents=True,
            exist_ok=True
        )

        temp_file = (
            temp_dir
            / f"{uuid.uuid4()}.conf"
        )

        temp_file.write_text(conf)

        return temp_file

    def get_slanted_configurations(
        self,
        slanted_jplm_config_file: Path
    ) -> Dict[str, Any]:

        with open(slanted_jplm_config_file) as file:
            configurations = json.load(file)

        common = Path(
            configurations["config"]
        )

        specific = Path(slanted_jplm_config_file).parents[2]
        common = (specific.parent / common).resolve()
    
        with open(common) as file:
            common_json = json.load(file)

        config = {}

        config["nv"] = int(
            common_json["number_of_rows"]
        )

        config["nh"] = int(
            common_json["number_of_columns"]
        )

        config["u"] = int(
            common_json["view_width"]
        )

        config["v"] = int(
            common_json["view_height"]
        )

        config["s"] = int(
            common_json[
                "transform_size"
            ]["maximum"][
                "inter-view"
            ]["horizontal"]
        )

        config["t"] = int(
            common_json[
                "transform_size"
            ]["maximum"][
                "inter-view"
            ]["vertical"]
        )

        config["min_s"] = int(
            common_json[
                "transform_size"
            ]["minimum"][
                "inter-view"
            ]["horizontal"]
        )

        config["min_t"] = int(
            common_json[
                "transform_size"
            ]["minimum"][
                "inter-view"
            ]["vertical"]
        )

        config["max_slant"] = int(
            common_json["max-slant"]
        )

        config["min_slant_u"] = int(
            common_json[
                "slant_size"
            ]["minimum"][
                "intra-view"
            ]["horizontal"]
        )

        config["min_slant_v"] = int(
            common_json[
                "slant_size"
            ]["minimum"][
                "intra-view"
            ]["vertical"]
        )

        config["lambda"] = float(
            configurations["lambda"]
        )

        return config

    def encode_lightfield_for_target_bpps(
        self,
        raw_lightfield: RAWLightFieldData,
        bpps: list[float]
    ):

        self.create_required_paths(
            raw_lightfield
        )

        lf_name = raw_lightfield.name
        self.results.setdefault(
            lf_name,
            {
                "raw_lightfield": raw_lightfield,
                "target_bpps": {}
            }
        )

        encoded_lfs = []

        for bpp in bpps:

            slanted_jplm_config = (
                self.json_configuration_path
                / raw_lightfield.name
                / f"{raw_lightfield.name}_{get_bpp_str(bpp)}.json"
            )

            encoded_filename = (
                get_formatted_filename_for_lf(
                    path=self.get_encoded_path(
                        raw_lightfield
                    ),
                    lightfield=raw_lightfield,
                    bpp=bpp,
                    file_extension=self.encoded_extension
                )
            )

            log_filename = get_formatted_filename_for_lf(
                path=self.get_logs_path(raw_lightfield),
                lightfield=raw_lightfield,
                bpp=bpp,
                file_extension="txt",
            )

            all_logs_exist = all(
                log_filename.with_stem(f"{log_filename.stem}_rep_{rep+1}").is_file()
                for rep in range(self.repetitions)
            )

            encoded_lf = EncodedLightField(
                raw_lightfield.copy(),
                encoded_path=encoded_filename,
                target_bitrate=bpp,
                actual_bitrate=0,
                encoder_name="MuLE-Slanted"
            )

            self.results[lf_name]["target_bpps"].setdefault(bpp, {
                "encoded": {
                    "encoded_lf": encoded_lf,
                },
                "profile_encoder": None,
                "profile_decoder": None,
            })

            if not self.force_encoding and encoded_filename.is_file() and all_logs_exist:
                print(
                    f"Encoded file {encoded_filename} and log {log_filename} are valid. Skipping..."
                )
                _, obtained_bpp = self.compute_bytes_and_bpp(
                    encoded_filename,
                    raw_lightfield
                )
                encoded_lf.actual_bitrate = obtained_bpp
                encoded_lfs.append(encoded_lf)
                continue

            config_file = (
                self.create_slanted_configuration(
                    slanted_jplm_config
                )
            )

            config = self.get_slanted_configurations(
                slanted_jplm_config
            )

            command = [
                str(self.encoder_path),
                *MULE_SLANTED_ENCODER_TEMPLATE.format(
                    input_lf=str(raw_lightfield.raw_path) + "/",
                    output=encoded_filename,
                    config=config_file,
                    **config
                ).split()
            ]

            print(" ".join(command))

            try:
                execution_measurements = self.execute_command(
                    bpp=bpp,
                    command=command,
                    log_filename=log_filename,
                    lightfield=encoded_lf,
                )
            finally:
                config_file.unlink()

            if (
                execution_measurements is None
                or not execution_measurements.runs
                or not execution_measurements.runs[-1].success
            ):
                raise Exception(
                    f"Encoding failed for {lf_name} at bpp {bpp}"
                )

            _, obtained_bpp = self.compute_bytes_and_bpp(
                encoded_filename,
                raw_lightfield
            )
            encoded_lf.actual_bitrate = obtained_bpp

            self.results[lf_name]["target_bpps"][bpp]["profile_encoder"] = {
                "encoder": execution_measurements
            }

            encoded_lfs.append(encoded_lf)

        return encoded_lfs

    def decode(
        self,
        encoded_lightfield: EncodedLightField
    ):

        lf_name = encoded_lightfield.name
        bpp = encoded_lightfield.target_bitrate
        self.results.setdefault(lf_name, {"target_bpps": dict()})
        self.results[lf_name]["target_bpps"].setdefault(bpp, dict())

        slanted_jplm_config = (
            self.json_configuration_path
            / encoded_lightfield.name
            / f"{encoded_lightfield.name}_{get_bpp_str(bpp)}.json"
        )

        config_file = (
            self.create_slanted_configuration(
                slanted_jplm_config
            )
        )

        config = self.get_slanted_configurations(
            slanted_jplm_config
        )

        bpp_str = get_bpp_str(bpp)

        decoded_dir = (
            self.get_decoded_path(encoded_lightfield)
            / "ppm"
            / f"{lf_name}_{bpp_str}"
        )

        decoded = RAW_RGB_PPM_LightField_Data(
            lightfield=encoded_lightfield,
            ppm_path=decoded_dir,
            bpp_for_naming=bpp
        )

        # Override the path because MuLE writes directly into decoded_dir
        decoded.raw_path = decoded_dir

        decoded.raw_path.mkdir(
            parents=True,
            exist_ok=True
        )

        print("decoded_dir =", decoded_dir)
        print("decoded.raw_path =", decoded.raw_path)

        log_filename = get_formatted_filename_for_lf(
            path=self.get_logs_path(encoded_lightfield),
            lightfield=encoded_lightfield,
            bpp=bpp,
            file_extension="txt",
        )

        command = [
            str(self.decoder_path),
            *MULE_SLANTED_DECODER_TEMPLATE.format(
                output_lf=decoded_dir,
                input_lf=encoded_lightfield.encoded_path,
                config=config_file,
                **config
            ).split()
        ]
        

        print(" ".join(command))

        try:
            execution_measurements = self.execute_command(
                bpp=bpp,
                command=command,
                log_filename=log_filename,
                lightfield=decoded,
            )
            
            print(" ".join(command))

            import shutil

            parent_dir = decoded_dir.parent
            prefix = f"{lf_name}_{bpp_str}"

            # MuLE generates:
            # greek_005000_000.ppm
            #
            # convert to:
            # greek_005/000_000.ppm

            for ppm in parent_dir.glob(f"{prefix}*.ppm"):

                new_name = ppm.name[len(prefix):]

                destination = decoded_dir / new_name

                print(f"Moving {ppm} -> {destination}")

                shutil.move(
                    str(ppm),
                    str(destination)
                )

            nested = decoded_dir / f"{lf_name}_{bpp_str}"

            if nested.exists():
                shutil.rmtree(nested)
    
        finally:
            config_file.unlink()

        if (
            execution_measurements is None
            or not execution_measurements.runs
            or not execution_measurements.runs[-1].success
        ):
            raise Exception(
                f"Decoding failed for {lf_name} at bpp {bpp}"
            )

        self.results[lf_name]["target_bpps"][bpp]["decoded"] = decoded
        self.results[lf_name]["target_bpps"][bpp]["profile_decoder"] = {
            "decoder": execution_measurements
        }

        return decoded