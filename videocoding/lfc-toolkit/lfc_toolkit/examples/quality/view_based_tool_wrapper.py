import abc
import json
from pathlib import Path
from typing import Union

import numpy as np
from scipy.stats import hmean
from tqdm import tqdm

from lfc_toolkit.src.data_handlers.formatters import (
    get_formatted_filename_for_lf,
    get_view_name_with_leading_zeros,
)
from lfc_toolkit.src.data_handlers.lightfield import RAWLightFieldData
from lfc_toolkit.src.quality.quality_tool_wrapper import QualityToolWrapper


class ViewBasedQualityToolWrapper(QualityToolWrapper):
    def __init__(self, required_format, reports_path, tool_name):
        QualityToolWrapper.__init__(
            self, reports_path=reports_path, required_format=required_format
        )
        self.__tool_name = tool_name

    def _call_metrics(
        self,
        original_lightfield: RAWLightFieldData,
        decoded_lightfield: RAWLightFieldData,
    ) -> Union[str | Path]:

        output_report = get_formatted_filename_for_lf(
            self.reports_path,
            decoded_lightfield,
            bpp=decoded_lightfield.bpp_for_naming,
            file_extension="json",
            extra=self.__tool_name,
        )

        scan_order = original_lightfield.scan_order
        scan_list = scan_order(
            original_lightfield.n_views_width * original_lightfield.step_width,
            original_lightfield.n_views_height * original_lightfield.step_height,
            original_lightfield.initial_width,
            original_lightfield.initial_height,
            original_lightfield.step_width,
            original_lightfield.step_height,
        )

        list_of_frame_results = list()
        print(f"Computing quality metrics with {self.__tool_name} tool...")

        for j, i in tqdm(scan_list):
            view_name = get_view_name_with_leading_zeros(j, i)
            view_filename = f"{view_name}.{self._required_format}"
            frame_results = self._call_metrics_for_single_view(
                original_filename=Path(original_lightfield.raw_path) / view_filename,
                decoded_filename=Path(decoded_lightfield.raw_path) / view_filename,
            )
            list_of_frame_results.append(
                {"frameNum": len(list_of_frame_results), "metrics": frame_results}
            )
        print("Done computing quality metrics")

        pooled_metrics = dict()
        metrics = list_of_frame_results[0]["metrics"].keys()

        for metric in metrics:

            values = [d["metrics"][metric] for d in list_of_frame_results]
            pooled_metrics[metric] = {
                "min": np.max(values),
                "max": np.min(values),
                "mean": np.mean(values),
                "harmonic_mean": hmean(values),
            }

        results = {"frames": list_of_frame_results, "pooled_metrics": pooled_metrics}

        with open(output_report, "w") as file:
            json.dump(results, file, indent=4)

        return output_report

    @abc.abstractmethod
    def _call_metrics_for_single_view(
        self, original_filename: Union[str | Path], decoded_filename: Union[str | Path]
    ) -> dict:
        pass