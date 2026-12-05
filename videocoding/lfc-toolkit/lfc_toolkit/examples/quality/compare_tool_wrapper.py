"""
Author: Ismael Seidel
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)

Description:
    This module handles quality metrics computation with the COMPARE tool.
"""

import subprocess
from pathlib import Path
from typing import Union

from .view_based_tool_wrapper import ViewBasedQualityToolWrapper

COMPARE_METRICS_COMMAND_TEMPLATE = """
compare
-verbose
-metric {metric}
{original_ppm}
{decoded_ppm}
/dev/null
"""

class CompareMetrics(ViewBasedQualityToolWrapper):
    def __init__(self, reports_path="./reports"):
        ViewBasedQualityToolWrapper.__init__(
            self, reports_path=reports_path, required_format="ppm", tool_name="compare"
        )

    def _call_metrics_for_single_view(
        self, original_filename: Union[str | Path], decoded_filename: Union[str | Path]
    ) -> dict:
        """
        Get metrics for a single view of the light field
        
        :param original_filename: Path to original input file
        :type original_filename: Union[str | Path]
        :param decoded_filename: Path to decoded output file
        :type decoded_filename: Union[str | Path]
        :return: Dictionary with metrics calculated and its values
        :rtype: dict
        """

        results = dict()

        metrics = ["PSNR"]  # "AE", "NCC", "PHASH",
        # "Fuzz", "MAE", "MEPP", "MSE", "PAE", "RMSE"

        for metric in metrics:
            command = COMPARE_METRICS_COMMAND_TEMPLATE.format(
                metric=metric,
                original_ppm=original_filename,
                decoded_ppm=decoded_filename,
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

            metrics_results = dict()

            for line in sanitized_output.splitlines()[-5:-1]:
                channel, value = line.lstrip().split(":")
                if channel == "all":
                    channel = "rgb"
                metrics_results[metric.lower() + "_" + channel] = float(value)

            results.update(metrics_results)

        return results