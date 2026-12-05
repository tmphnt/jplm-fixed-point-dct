"""
Author: Ismael Seidel
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)

Description:
    JPLMMetrics is a class derived from the QualityWrapper class, used to calculate
    quality metrics for the JPLM codec. Currently, the Quality Wrapper is able to handle all
    codecs computations.
"""

import subprocess
from pathlib import Path
from typing import Union

from lfc_toolkit.src.data_handlers.formatters import \
    get_formatted_filename_for_lf
from lfc_toolkit.src.data_handlers.lightfield import RAWLightFieldData
from lfc_toolkit.src.quality.quality_tool_wrapper import QualityToolWrapper

JPLM_METRICS_COMMAND_TEMPLATE = """
{jplm_bin}/utils/compute_lightfield_quality_metrics
-ib {original_pgx_path}
-it {decoded_pgx_path}
-t {n_views_width}
-s {n_views_height}
-all
"""


class JPLMMetrics(QualityToolWrapper):
    def __init__(self, jplm_bin, reports_path="./reports"):
        QualityToolWrapper.__init__(
            self, reports_path=reports_path, required_format="pgx"
        )
        self.__jplm_bin = jplm_bin

    def _call_metrics(
        self,
        original_lightfield: RAWLightFieldData,
        decoded_lightfield: RAWLightFieldData,
    ) -> Path:
        
        """
        Get metrics for a light field encoded and decoded with JPLM codec

        :param original_lightfield: Originial input light field as RAW object
        :type original_lightfield: RAWLightFieldData
        :param decoded_lightfield: Decoded output light field as RAW object
        :type decoded_lightfield: RAWLightFieldData
        :return: Path to output report
        :rtype: str | Path
        """
        
        output_report = get_formatted_filename_for_lf(
            self.reports_path,
            decoded_lightfield,
            bpp=decoded_lightfield.bpp_for_naming,
            file_extension="log",
            extra="JPLM",
        )

        command = JPLM_METRICS_COMMAND_TEMPLATE.format(
            jplm_bin=self.__jplm_bin,
            original_pgx_path=original_lightfield.raw_path,
            decoded_pgx_path=decoded_lightfield.raw_path,
            n_views_width=decoded_lightfield.n_views_width,
            n_views_height=decoded_lightfield.n_views_height,
        ).split()

        res = subprocess.run(
            command,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
        )

        sanitized_output = "".join(
            [char for char in res.stdout if char.isprintable() or char == "\n"]
        )
        output_report.write_text(sanitized_output)

        if res.returncode != 0:
            print("Got error running jplm metrics tool")
            print(res.stderr)
            return None

        return output_report