import json
from collections import OrderedDict
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Dict, List, Optional

import bjontegaard as bd
import numpy as np
import prettytable

from lfc_toolkit.src.configuration.configuration_reader import \
    ConfigurationReader
from lfc_toolkit.src.data_handlers.lightfield import LightField
from lfc_toolkit.src.quality.rd_curve import RDCurve


@dataclass(frozen=True)
class BDWrapper:
    method: str = "akima"
    interpolator: bool = False
    require_matching_points: bool = False
    min_overlap: float = 0.0 # The overlap should be added as a result in the future.
    
    
    def compute_bd_rate(self, anchor: Any, test: Any) -> float:
        """Computes the BD-Rate between two RD curves.

        :param anchor: Anchor RD curve
        :type anchor: RDCurve
        :param test: Test RD curve
        :type test: RDCurve
        :return: BD-Rate value as percentage
        :rtype: float
        """
        rate_anchor = np.asarray(anchor.rd_curve.rate)
        dist_anchor = np.asarray(anchor.rd_curve.distortion)
        rate_test = np.asarray(test.rd_curve.rate)
        dist_test = np.asarray(test.rd_curve.distortion)
        
        bd_rate = bd.bd_rate(
            rate_anchor=rate_anchor,
            dist_anchor=dist_anchor,
            rate_test=rate_test,
            dist_test=dist_test,
            method=self.method,
            require_matching_points = False,
        )
        
        return bd_rate
    
    def compute_bd_distortion(self, anchor: Any, test: Any) -> float:
        """Computes the BD-Distortion between two RD curves.

        :param anchor: Anchor RD curve
        :type anchor: RDCurve
        :param test: Test RD curve
        :type test: RDCurve
        :return: BD-Distortion value
        :rtype: float
        """
        rate_anchor = np.asarray(anchor.rd_curve.rate)
        dist_anchor = np.asarray(anchor.rd_curve.distortion)
        rate_test = np.asarray(test.rd_curve.rate)
        dist_test = np.asarray(test.rd_curve.distortion)
        
        bd_psnr = bd.bd_psnr(
            rate_anchor=rate_anchor,
            dist_anchor=dist_anchor,
            rate_test=rate_test,
            dist_test=dist_test,
            method=self.method,
            require_matching_points = False,
        )
        
        return bd_psnr
        
    def create_json_report(
        self,
        anchor: Any,
        rd_curves: List[Any],
        lightfield: LightField, 
        rd_plot_config: Dict[str, Any],
        configuration_reader: ConfigurationReader,
        iteration: Optional[int] = None,
    ) -> Path:
        """Creates JSON report with BD rates, maintaining lightfield order from configuration.

        :param anchor: Anchor RD curve view
        :type anchor: Any
        :param rd_curves: List of RD curve views to compare
        :type rd_curves: List[Any]
        :param lightfield: Light field data
        :type lightfield: LightField
        :param rd_plot_config: RD plot configuration
        :type rd_plot_config: Dict[str, Any]
        :param configuration_reader: Configuration reader instance
        :type configuration_reader: ConfigurationReader
        :param iteration: RD plot configuration iteration number
        :type iteration: Optional[int]
        :return: Path to the created JSON report file
        :rtype: Path
        """

        lightfield_name = lightfield.name
        lightfields = configuration_reader.lightfield_names
        metrics = rd_plot_config["metrics"]
        anchor_encoder = anchor.rd_curve.codec_name
        anchor_label = anchor.rd_curve.title

        output_path = Path(configuration_reader["bd_reports"]["bd_results_path"])
        output_path.mkdir(parents=True, exist_ok=True)
        iter_suffix = f"_iter{iteration}" if iteration is not None else ""
        json_filename = output_path / f"bd_report_for_anchor_{anchor_encoder}{iter_suffix}.json"

        report = []
        if json_filename.exists() and json_filename.stat().st_size > 0:
            try:
                with open(json_filename, "r") as json_file:
                    report = json.load(json_file)
            except json.JSONDecodeError:
                report = []

        for rd_curve in (rc for rc in rd_curves if rc != anchor):
            metric = rd_curve.rd_curve.distortion_name
            test_encoder = rd_curve.rd_curve.codec_name
            test_label = rd_curve.rd_curve.title

            existing_entry = next(
                (e for e in report 
                if e["anchor-encoder"] == anchor_encoder 
                and e["test-encoder"] == test_encoder),
                None
            ) or {
                "anchor-encoder": anchor_encoder,
                "anchor-label": anchor_label,
                "test-encoder": test_encoder,
                "test-label": test_label,
                "interpolation-method": self.method,
                "results": OrderedDict()
            }
            
            if existing_entry not in report:
                report.append(existing_entry)

            bd_rate = self.compute_bd_rate(anchor=anchor, test=rd_curve)
            bd_distortion = self.compute_bd_distortion(anchor=anchor, test=rd_curve)
            
            if bd_rate is None or bd_distortion is None:
                continue

            existing_entry["results"].setdefault(metric, OrderedDict())
            existing_entry["results"][metric][lightfield_name] = {
                "bd-rate": bd_rate,
                "overlap-bd-rate": "WIP",
                "bd-distortion": bd_distortion,
                "overlap-bd-distortion": "WIP"
            }

        for entry in report:
            entry["results"] = {
                metric: OrderedDict(
                    (lf, entry["results"][metric][lf]) 
                    for lf in lightfields 
                    if lf in entry["results"].get(metric, {})
                )
                for metric in metrics 
                if metric in entry["results"]
            }

        with open(json_filename, "w") as json_file:
            json.dump(report, json_file, indent=2)
        
        return json_filename

    @staticmethod
    def create_bd_rate_tables(
        configuration_reader: ConfigurationReader,
        report_jsons: List[Path],
        iteration: Optional[int] = None
        ) -> None:
        """Generates BD-rate tables from JSON report files.

        :param configuration_reader: Configuration reader instance
        :type configuration_reader: ConfigurationReader
        :param report_jsons: List of paths of json reports
        :type Path
        :type iteration: Optional[int]
        :return: None
        :rtype: None
        """

        results_path = Path(configuration_reader["bd_reports"]["bd_results_path"])
        formats = configuration_reader["bd_reports"]["table_formats"]
        print_text = configuration_reader["bd_reports"].get("print_text", True)
        iter_suffix = f"_iter{iteration}" if iteration is not None else ""

        for json_file in report_jsons:
            if not json_file.exists():
                print(f"WARNING: BD report not found: {json_file}")
                continue
            with open(json_file, 'r') as f:
                try:
                    data = json.load(f)
                except json.JSONDecodeError:
                    continue

            grouped: Dict[str, Dict[str, Dict[str, Any]]] = {}
            test_encoders_by_anchor: Dict[str, List[str]] = {}

            for entry in data:
                anchor = entry["anchor-encoder"]
                test = entry["test-encoder"]

                grouped.setdefault(anchor, {})
                test_encoders_by_anchor.setdefault(anchor, [])
                if test not in test_encoders_by_anchor[anchor]:
                    test_encoders_by_anchor[anchor].append(test)

                for metric, lf_results in entry["results"].items():
                    grouped[anchor].setdefault(metric, {})
                    grouped[anchor][metric][test] = lf_results

            for anchor, metrics_dict in grouped.items():
                test_encoders = test_encoders_by_anchor[anchor]

                for metric, per_test_results in metrics_dict.items():
                    lightfields_present = [
                        lf for lf in configuration_reader.lightfield_names
                        if any(lf in per_test_results.get(test, {}) for test in test_encoders)
                    ]

                    table = prettytable.PrettyTable()
                    table.set_style(prettytable.MSWORD_FRIENDLY)
                    title = f"{metric}-based BD-Rates (w.r.t {anchor})"
                    table.title = title
                    table.field_names = ["Category", "Lightfield"] + test_encoders

                    for lf in lightfields_present:
                        category = configuration_reader.get_lightfield_configuration(name=lf).get("category", "None")
                        row = [category, lf]
                        for test in test_encoders:
                            lf_entry = per_test_results.get(test, {}).get(lf)
                            if lf_entry is None:
                                row.append("N/A")
                            else:
                                row.append(f"{lf_entry['bd-rate']:.2f}")
                        table.add_row(row)

                    if print_text:
                        print('\n' + table.get_string())

                    for fmt in formats:
                        output_dir = results_path / "tables" / fmt
                        output_dir.mkdir(parents=True, exist_ok=True)

                        filename = output_dir / f"{metric}_BD_rates_wrt_{anchor}{iter_suffix}.{fmt}"

                        if fmt == "latex":
                            content = table.get_latex_string().replace(
                                r"\begin{tabular}",
                                f"\\begin{{tabular}}\n\\caption{{{title}}}",
                                1
                            )
                        elif fmt == "html" or fmt == "mediawiki":
                            content = table.get_html_string()
                        elif fmt == "json":
                            content = table.get_json_string()
                        elif fmt == "csv":
                            content = table.get_csv_string()
                        elif fmt == "text":
                            content = table.get_string()

                        with open(filename, 'w') as f:
                            f.write(content)