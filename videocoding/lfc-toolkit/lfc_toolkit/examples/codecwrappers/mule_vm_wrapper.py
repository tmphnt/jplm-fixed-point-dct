import json
import shutil
import subprocess
import tempfile
import uuid
from pathlib import Path
from typing import Union

from lfc_toolkit.src.codecwrappers.codec_wrapper import CodecWrapper
from lfc_toolkit.src.data_handlers.formatters import (
    get_bpp_str, get_formatted_filename_for_lf)
from lfc_toolkit.src.data_handlers.lightfield import (
    EncodedLightField, RAW_RGB_PPM_LightField_Data, RAWLightFieldData)

MULE_VM_ENCODER_COMMAND_TEMPLATE = """
{vm_bin}/jpl-vm-encoder-bin
--type 0
--input {input}/
--output {output}
--config {config}
--mule {vm_bin}
"""

MULE_VM_DECODER_COMMAND_TEMPLATE = """
{vm_bin}/jpl-vm-decoder-bin
--type 0
--input {input} 
--output {output}/
--config {config}
--mule {vm_bin}
"""


def get_data_from_preffix(file_lines: list[str], preffix: str):
    for line in file_lines:
        if line.startswith(preffix):
            return line.removeprefix(preffix).strip()
    return ""


class MuleVMWrapper(CodecWrapper):
    def __init__(
        self,
        codec: str,
        codec_path: Union[str, Path],
        json_configuration_path: Union[str, Path],
        results_path: Union[str, Path],
        encoded_extension: str,
        repository: str,
        clear_log: bool = False,
        force_encoding: bool = False,
        num_cores: int = None,
        repetitions: int = 1
    ):
        CodecWrapper.__init__(
            self,
            codec=codec,
            codec_path=codec_path,
            results_path=results_path,
            clear_log=clear_log,
            encoded_extension=encoded_extension,
            force_encoding=force_encoding,
            num_cores=num_cores,
            repository=repository,
            repetitions=repetitions
        )
        self.json_configuration_path = Path(json_configuration_path)

    def create_required_paths(self, raw_lightfield):
        self.get_encoded_path(raw_lightfield).mkdir(parents=True, exist_ok=True)
        self.get_logs_path(raw_lightfield).mkdir(parents=True, exist_ok=True)

    def get_vm_config_from_jplm_config(self, jplm_config_file: Path) -> Path:
        with open(jplm_config_file, "r") as file:
            configurations: dict = json.load(file)
            specific = Path(jplm_config_file).parents[2]
            common = Path(configurations["config"])

        new_abs_path = (specific.parent / common).resolve()

        # Create a temporary file
        temp_dir = Path(tempfile.gettempdir())
        (temp_dir / "jpeg-pleno-ctc").mkdir(parents=True, exist_ok=True)
        temp_file = temp_dir / "jpeg-pleno-ctc" / f"{uuid.uuid4()}.json"

        shutil.copy(new_abs_path, temp_file)

        # trick for creating a VM configuration file from a JPLM configuration file.
        with open(temp_file, "r+", encoding="utf-8") as f:
            data = json.load(f)
            data["lambda"] = float(configurations["lambda"])
            data["type"] = "MuLE"
            data["offset"] = {"horizontal": 0, "vertical": 0}
            data["image_height"] = data["view_height"]
            data["image_width"] = data["view_width"]
            items_to_erase = ["view_height", "view_width", "part", "enum-cs", "use_xml_box", "border_policy", "number-of-colour-channels"]
            for item in items_to_erase:
                del data[item]
            f.seek(0)
            json.dump(data, f, indent=4)
            f.truncate()

        return Path(temp_file)

    def encode_lightfield_for_target_bpps(self, raw_lightfield: RAWLightFieldData, bpps: list[float]):
        self.create_required_paths(raw_lightfield)

        lf_name = raw_lightfield.name
        self.results.setdefault(lf_name, {"raw_lightfield": raw_lightfield, "target_bpps": dict()})

        encoded_lfs = list()

        for bpp in bpps:
            bpp_configuration = self.json_configuration_path / lf_name / f"{lf_name}_{get_bpp_str(bpp)}.json"

            vm_configuration_file = self.get_vm_config_from_jplm_config(jplm_config_file=bpp_configuration)

            encoded_filename = get_formatted_filename_for_lf(
                path=self.get_encoded_path(raw_lightfield=raw_lightfield),
                lightfield=raw_lightfield,
                bpp=bpp,
                file_extension=self.encoded_extension,
            )

            log_filename = get_formatted_filename_for_lf(
                path=self.get_logs_path(raw_lightfield=raw_lightfield),
                lightfield=raw_lightfield,
                bpp=bpp,
                file_extension="txt",
            )

            if not self.force_encoding and encoded_filename.is_file() and log_filename.is_file():
                print("LF file and log already exists. Skipping... ")

            else:
                command = MULE_VM_ENCODER_COMMAND_TEMPLATE.format(
                    vm_bin=(self.codec_path),
                    input=raw_lightfield.raw_path,
                    output=encoded_filename.parent,
                    config=str(vm_configuration_file),
                ).split()

                print(" ".join(command))

                res = subprocess.run(
                    command,
                    stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT,
                    text=True,
                )

                sanitized_output = "".join([char for char in res.stdout if char.isprintable() or char == "\n"])
                log_filename.write_text(sanitized_output)

                shutil.move(encoded_filename.parent / "output.LF", encoded_filename)

                if res.returncode != 0:
                    raise Exception(f"Check the logfile {log_filename}")

            _, obtained_bpp = self.compute_bytes_and_bpp(encoded_filename=encoded_filename, raw_lightfield=raw_lightfield)

            vm_configuration_file.unlink()

            encoded_lfs.append(
                EncodedLightField(
                    raw_lightfield.copy(),
                    encoded_path=encoded_filename,
                    target_bitrate=bpp,
                    actual_bitrate=obtained_bpp,
                    encoder_name="MuLE",
                )
            )

            self.results[lf_name]["target_bpps"].setdefault(bpp, dict())

            self.results[lf_name]["target_bpps"][bpp]["encoded"] = {
                "encoded_lf": encoded_lfs[-1],
                "log_filename": log_filename,
                # "configuration": data
            }

        return encoded_lfs

    def decode(self, encoded_lightfield: EncodedLightField) -> RAWLightFieldData:
        lightfield = encoded_lightfield.copy()
        lf_name = lightfield.name
        bpp = encoded_lightfield.target_bitrate
        self.results.setdefault(lf_name, {"target_bpps": dict()})
        self.results[lf_name]["target_bpps"].setdefault(bpp, dict())

        output_decoded_raw_lf = RAW_RGB_PPM_LightField_Data(
            lightfield=lightfield,
            ppm_path=f"{self.get_decoded_path(encoded_lightfield)}/ppm",
            bpp_for_naming=bpp,
        )

        bpp_configuration = self.json_configuration_path / lf_name / f"{lf_name}_{get_bpp_str(bpp)}.json"
        vm_configuration_file = self.get_vm_config_from_jplm_config(bpp_configuration)

        output_decoded_raw_lf.raw_path.mkdir(parents=True, exist_ok=True)

        command = MULE_VM_DECODER_COMMAND_TEMPLATE.format(
            vm_bin=(self.codec_path),
            input=encoded_lightfield.encoded_path,
            output=output_decoded_raw_lf.raw_path,
            config=str(vm_configuration_file),
        ).split()

        print(" ".join(command))

        res = subprocess.run(command, capture_output=True)

        vm_configuration_file.unlink()

        if res.returncode != 0:
            raise Exception(res.stderr)

        self.results[lf_name]["target_bpps"][bpp]["decoded"] = output_decoded_raw_lf

        return output_decoded_raw_lf
