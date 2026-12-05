import math
import os
import subprocess
from pathlib import Path
from typing import Union

from lfc_toolkit.src.codecwrappers.codec_wrapper import CodecWrapper
from lfc_toolkit.src.data_handlers.formatters import \
    get_formatted_filename_for_lf
from lfc_toolkit.src.data_handlers.lightfield import (
    EncodedLightField, RAW_Decoded_BT709_FR_YUV444p10le_LightField_Data,
    RAWLightFieldData)

X265_FIRST_PASS_COMMAND_TEMPLATE = """
{x265_path}/x265 
--input {yuv_filename}
--input-depth {bits_per_sample}
--input-csp {input_format}
--fps {fps}
--input-res {view_width}x{view_height}
--output-depth {bits_per_sample}
--profile {profile}
--tune {tune_metric}
--output /dev/null
--pass 1
--no-asm
--stats {stats_file}
"""


X265_SECOND_PASS_COMMAND_TEMPLATE = """
{x265_path}/x265 
--input {yuv_filename}
--input-depth {bits_per_sample}
--input-csp {input_format}
--fps {fps}
--input-res {view_width}x{view_height}
--output-depth {bits_per_sample}
--profile {profile}
--tune {tune_metric}
--{tune_metric}
--output {encoded_filename}
--bitrate {bitrate}
--pass 2
--log-level 4
--no-asm
--csv {csv_filename}
--stats {stats_file}
"""


FFMPEG_HEVC_DECODE_TEMPLATE = """
ffmpeg 
-y
-i {input_h265}
{output_filename}
"""


class x265RateControlWrapper(CodecWrapper):
    def __init__(
        self,
        codec: str,
        codec_path: Union[str, Path],
        results_path: Union[str, Path],
        encoded_extension: str,
        clear_log: bool = False,
        force_encoding: bool = False,
        num_cores: int = None,
        fps: int = 30,
        tune_metric: str = "psnr",
        repository=None,
        precision: float = 0.01,
        max_iterations: int = 20,
        repetitions: int = 1,
    ):
        CodecWrapper.__init__(
            self,
            codec_path=codec_path,
            codec=codec,
            results_path=results_path,
            clear_log=clear_log,
            encoded_extension=encoded_extension,
            force_encoding=force_encoding,
            num_cores=num_cores,
            repository=repository,
            repetitions=repetitions
        )
        self.tune_metric: str = tune_metric
        self.fps: int = fps
        self.precision: float = precision
        self.max_iterations: int = max_iterations

    def get_target_bitrate_kbps_from_bpp(self, bpp: float, raw_lightfield: RAWLightFieldData):
        return math.ceil((raw_lightfield.get_number_of_pixels_per_view() * bpp * self.fps) / 1000)

    def get_stats_path(self, raw_lightfield: RAWLightFieldData):
        return self.results_path / f"{raw_lightfield.name}/stats"

    def get_csv_path(self, raw_lightfield: RAWLightFieldData):
        return self.results_path / f"{raw_lightfield.name}/csv"

    def create_required_paths(self, raw_lightfield: RAWLightFieldData):
        self.get_stats_path(raw_lightfield).mkdir(parents=True, exist_ok=True)
        self.get_encoded_path(raw_lightfield).mkdir(parents=True, exist_ok=True)
        self.get_csv_path(raw_lightfield).mkdir(parents=True, exist_ok=True)

    def _run_second_pass(
        self,
        raw_lightfield: RAWLightFieldData,
        stats_filename: Union[str, Path],
        bpp: float,
        bitrate_kbps: float,
    ):
        encoded_filename = get_formatted_filename_for_lf(
            path=self.get_encoded_path(raw_lightfield=raw_lightfield),
            lightfield=raw_lightfield,
            bpp=bpp,
            file_extension="h265",
        )
        csv_filename = get_formatted_filename_for_lf(
            path=self.get_csv_path(raw_lightfield=raw_lightfield),
            lightfield=raw_lightfield,
            bpp=bpp,
            file_extension="csv",
        )

        csv_filename.unlink(missing_ok=True)

        assert raw_lightfield.bits_per_sample == 10

        command = X265_SECOND_PASS_COMMAND_TEMPLATE.format(
            x265_path=(self.codec_path / "build"),
            yuv_filename=raw_lightfield.raw_path,
            bits_per_sample=raw_lightfield.bits_per_sample,
            input_format="i444",
            fps=self.fps,
            view_width=raw_lightfield.view_width,
            view_height=raw_lightfield.view_height,
            profile="main444-10",
            tune_metric=self.tune_metric,
            stats_file=stats_filename,
            bitrate=bitrate_kbps,
            encoded_filename=encoded_filename,
            csv_filename=csv_filename,
        ).split()

        res = subprocess.run(command, cwd=(self.codec_path / "build"), capture_output=True)

        if res.returncode != 0:
            raise Exception(res.stderr)

        _, obtained_bpp = self.compute_bytes_and_bpp(encoded_filename=encoded_filename, raw_lightfield=raw_lightfield)
        obtained_bitrate = self.get_target_bitrate_kbps_from_bpp(bpp=obtained_bpp, raw_lightfield=raw_lightfield)
        return (obtained_bitrate, obtained_bpp)

    def create_required_paths(self, raw_lightfield):
        os.makedirs(self.get_stats_path(raw_lightfield=raw_lightfield), exist_ok=True)
        os.makedirs(self.get_encoded_path(raw_lightfield=raw_lightfield), exist_ok=True)
        os.makedirs(self.get_csv_path(raw_lightfield=raw_lightfield), exist_ok=True)

    def __run_first_pass(self, raw_lightfield: RAWLightFieldData, stats_filename: Union[str, Path]):
        command = X265_FIRST_PASS_COMMAND_TEMPLATE.format(
            x265_path=(self.codec_path / "build"),
            yuv_filename=raw_lightfield.raw_path,
            bits_per_sample=10,
            input_format="i444",
            fps=self.fps,
            view_width=raw_lightfield.view_width,
            view_height=raw_lightfield.view_height,
            profile="main444-10",
            tune_metric=self.tune_metric,
            stats_file=stats_filename,
        ).split()

        res = subprocess.run(command, cwd=(self.codec_path / "build"), capture_output=True)

        if res.returncode != 0:
            raise Exception(res.stderr)

    def encode_lightfield_for_target_bpps(
        self,
        raw_lightfield: RAWLightFieldData,
        bpps: list[float],
    ) -> list[tuple[EncodedLightField, float]]:
        self.create_required_paths(raw_lightfield)

        lf_name = raw_lightfield.name
        self.results.setdefault(lf_name, {"raw_lightfield": raw_lightfield, "target_bpps": dict()})

        stats_filename = get_formatted_filename_for_lf(
            path=self.get_stats_path(raw_lightfield=raw_lightfield),
            lightfield=raw_lightfield,
            bpp=None,
            file_extension="log",
        )

        print("Running x265 first pass")
        self.__run_first_pass(raw_lightfield, stats_filename)

        results = list()

        for bpp in bpps:

            def target_found(val):
                print(abs(bpp - val), bpp * self.precision)
                return abs(bpp - val) <= bpp * self.precision

            self.results[lf_name]["target_bpps"][bpp] = {
                "encoded": {
                    "stats_filename": stats_filename,
                }
            }
            history = list()

            print("Searching bpp", bpp)
            inital_bitrate = self.get_target_bitrate_kbps_from_bpp(bpp=bpp, raw_lightfield=raw_lightfield)
            computed_bitrate = inital_bitrate

            _, obtained_bpp = self._run_second_pass(
                raw_lightfield=raw_lightfield, stats_filename=stats_filename, bpp=bpp, bitrate_kbps=computed_bitrate
            )
            history.append((computed_bitrate, obtained_bpp))

            print("Obtained bitrate:", obtained_bpp)

            if target_found(obtained_bpp):
                print("Found", obtained_bpp)
                encoded_filename = get_formatted_filename_for_lf(
                    path=self.get_encoded_path(raw_lightfield=raw_lightfield), lightfield=raw_lightfield, bpp=bpp, file_extension="h265"
                )
                results.append(
                    EncodedLightField(
                        raw_lightfield.copy(), encoded_path=encoded_filename, target_bitrate=bpp, actual_bitrate=obtained_bpp, encoder_name="x265"
                    )
                )
                self.results[lf_name]["target_bpps"][bpp]["encoded"].update(
                    {"encoded_lf": results[-1], "add_to_log": {"target_kbps": computed_bitrate}}
                )
                continue
            print("Not found yet...")

            start = 0
            end = 0

            found = False

            if obtained_bpp > bpp:
                while obtained_bpp > bpp:
                    computed_bitrate_old = computed_bitrate
                    computed_bitrate = int(computed_bitrate / 2)
                    print(f"Looking for the correct interval ({computed_bitrate}, {computed_bitrate_old})")
                    _, obtained_bpp = self._run_second_pass(
                        raw_lightfield=raw_lightfield, stats_filename=stats_filename, bpp=bpp, bitrate_kbps=computed_bitrate
                    )
                    history.append((computed_bitrate, obtained_bpp))

                    if target_found(obtained_bpp):
                        print("Found", obtained_bpp)
                        encoded_filename = get_formatted_filename_for_lf(
                            path=self.get_encoded_path(raw_lightfield=raw_lightfield), lightfield=raw_lightfield, bpp=bpp, file_extension="h265"
                        )
                        results.append(
                            EncodedLightField(
                                raw_lightfield.copy(),
                                encoded_path=encoded_filename,
                                target_bitrate=bpp,
                                actual_bitrate=obtained_bpp,
                                encoder_name="x265",
                            )
                        )
                        self.results[lf_name]["target_bpps"][bpp]["encoded"].update(
                            {"encoded_lf": results[-1], "add_to_log": {"target_kbps": computed_bitrate}}
                        )
                        found = True
                        break
                start = computed_bitrate
                end = computed_bitrate_old
            else:
                while obtained_bpp < bpp:
                    computed_bitrate_old = computed_bitrate
                    computed_bitrate = int(computed_bitrate * 2)
                    print(f"Looking for the correct interval ({computed_bitrate}, {computed_bitrate_old})")
                    _, obtained_bpp = self._run_second_pass(
                        raw_lightfield=raw_lightfield, stats_filename=stats_filename, bpp=bpp, bitrate_kbps=computed_bitrate
                    )
                    history.append((computed_bitrate, obtained_bpp))

                    if target_found(obtained_bpp):
                        print("Found: ", obtained_bpp)
                        encoded_filename = get_formatted_filename_for_lf(
                            path=self.get_encoded_path(raw_lightfield=raw_lightfield), lightfield=raw_lightfield, bpp=bpp, file_extension="h265"
                        )
                        results.append(
                            EncodedLightField(
                                raw_lightfield.copy(),
                                encoded_path=encoded_filename,
                                target_bitrate=bpp,
                                actual_bitrate=obtained_bpp,
                                encoder_name="x265",
                            )
                        )
                        self.results[lf_name]["target_bpps"][bpp]["encoded"].update(
                            {"encoded_lf": results[-1], "add_to_log": {"target_kbps": computed_bitrate}}
                        )
                        found = True
                        break
                start = computed_bitrate_old
                end = computed_bitrate

            print(start, end)

            if found:
                break

            for it in range(2, self.max_iterations):
                print("Iteration counter", it)
                bitrate_half = int((start + end) / 2)

                print("Testing with", bitrate_half)

                _, obtained_bpp = self._run_second_pass(
                    raw_lightfield=raw_lightfield, stats_filename=stats_filename, bpp=bpp, bitrate_kbps=bitrate_half
                )
                history.append((bitrate_half, obtained_bpp))

                print("Obtained bpp", obtained_bpp)

                if target_found(obtained_bpp):
                    print("Found", obtained_bpp)
                    encoded_filename = get_formatted_filename_for_lf(
                        path=self.get_encoded_path(raw_lightfield=raw_lightfield), lightfield=raw_lightfield, bpp=bpp, file_extension="h265"
                    )
                    results.append(
                        EncodedLightField(
                            raw_lightfield.copy(), encoded_path=encoded_filename, target_bitrate=bpp, actual_bitrate=obtained_bpp, encoder_name="x265"
                        )
                    )
                    self.results[lf_name]["target_bpps"][bpp]["encoded"].update(
                        {"encoded_lf": results[-1], "add_to_log": {"target_kbps": bitrate_half}}
                    )
                    found = True
                    break

                print("Not found...")

                if obtained_bpp > bpp:
                    end = bitrate_half
                else:
                    start = bitrate_half

                print(start, end)

            if found:
                continue

            print("Not found during iterations, should get the closest one...")

            closest_bpp_distance = float("inf")
            closest_bitrate = 0
            for bitrate, obtained_bpp in history:
                distance = abs(obtained_bpp - bpp)
                if distance < closest_bpp_distance:
                    closest_bpp_distance = distance
                    closest_bitrate = bitrate

            # runs another time to generate the required report at the bitrate with smaller error
            _, obtained_bpp = self.__run_second_pass(
                raw_lightfield=raw_lightfield, stats_filename=stats_filename, bpp=bpp, bitrate_kbps=closest_bitrate
            )

            encoded_filename = get_formatted_filename_for_lf(
                path=self.get_encoded_path(raw_lightfield=raw_lightfield), lightfield=raw_lightfield, bpp=bpp, file_extension="h265"
            )
            results.append(
                EncodedLightField(
                    raw_lightfield.copy(), encoded_path=encoded_filename, target_bitrate=bpp, actual_bitrate=obtained_bpp, encoder_name="x265"
                )
            )
            self.results[lf_name]["target_bpps"][bpp]["encoded"].update({"encoded_lf": results[-1], "add_to_log": {"target_kbps": closest_bitrate}})

        return results

    def decode(self, encoded_lightfield: EncodedLightField):
        decoded_path = self.get_decoded_path(encoded_lightfield) / "yuv"
        decoded_path.mkdir(parents=True, exist_ok=True)

        lf_name = encoded_lightfield.name
        bpp = encoded_lightfield.target_bitrate
        self.results.setdefault(lf_name, {"target_bpps": dict()})
        self.results[lf_name]["target_bpps"].setdefault(bpp, dict())

        encoded_filename = encoded_lightfield.encoded_path
        output_yuv_filename = get_formatted_filename_for_lf(
            decoded_path,
            lightfield=encoded_lightfield,
            bpp=encoded_lightfield.target_bitrate,
            file_extension="yuv",
        )

        command = FFMPEG_HEVC_DECODE_TEMPLATE.format(
            input_h265=encoded_filename,
            output_filename=output_yuv_filename,
        ).split()

        res = subprocess.run(command, cwd=(self.codec_path / "build"), capture_output=True)

        if res.returncode != 0:
            raise Exception(res.stderr)

        output_decoded_raw_lf = RAW_Decoded_BT709_FR_YUV444p10le_LightField_Data(
            lightfield=encoded_lightfield.copy(),
            decoded_filename=output_yuv_filename,
            bpp_for_naming=encoded_lightfield.target_bitrate,
        )

        self.results[lf_name]["target_bpps"][bpp]["decoded"] = output_decoded_raw_lf

        return output_decoded_raw_lf
