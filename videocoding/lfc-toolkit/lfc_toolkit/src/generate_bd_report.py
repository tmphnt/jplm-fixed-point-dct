"""
Author: Leonardo de Sousa Marques
Affiliation: Embedded Computing Lab (ECL), Federal University of Santa Catarina (UFSC)

Description:
    This module computes Bjontegaard-Delta (BD) rate/distortion values and generates
    the corresponding JSON reports and summary tables, independently from the
    rate-distortion plot generation. Whenever a codec's RD report (created by
    generate_rd_plots.py) is not available yet, the R-D curve required for the BD
    computation is (re)built from scratch, using the raw quality metric reports and
    encoded bitstreams.
"""

import os
import sys
from pathlib import Path
from typing import Any, Dict, List, Optional, Tuple

# Add the parent directory to the Python path
sys.path.append(os.path.abspath(os.path.join(os.path.dirname(__file__), "..")))

from lfc_toolkit.src.configuration.configuration_reader import (
    ConfigurationReader, read_config_from_argv)
from lfc_toolkit.src.ctc.lightfield_factory import LightFieldFactory
from lfc_toolkit.src.data_handlers.formatters import \
    get_formatted_filename_for_rd_report
from lfc_toolkit.src.data_handlers.lightfield import LightField
from lfc_toolkit.src.quality.bd_wrapper import BDWrapper
from lfc_toolkit.src.quality.rd_curve import RDCurve
from lfc_toolkit.src.quality.rd_plot import (RDCurveFromVMAFLikeReports,
                                             RDCurveMatplotlibView,
                                             process_sample_file)


def get_rates_and_distortions_for_codec(
    codec_name: str,
    codec_info: Dict[str, Any],
    is_sample: bool,
    lightfield: LightField,
    encoded_lightfield: LightField,
    path: str,
    tool_short_name: str,
    encoded_path: str,
    encoded_extension: str,
    target_rates: List[float],
    distortion_name: str,
    configuration: ConfigurationReader,
    iteration: Optional[int] = None,
) -> Tuple[List[float], List[float]]:
    """Gets the rate and distortion values used to build a codec's R-D curve.

    If an RD report (created by generate_rd_plots.py's create_json) already exists
    for this codec and lightfield, its cached values are reused. Otherwise, the
    values are (re)computed from scratch from the raw quality metric reports and
    encoded bitstreams (or from the sample codec's own cached results).

    :param codec_name: Name of the codec
    :type codec_name: str
    :param codec_info: Codec configuration entry
    :type codec_info: Dict[str, Any]
    :param is_sample: Whether the codec is a sample (pre-computed) codec
    :type is_sample: bool
    :param lightfield: Decoded (raw) light field used by the quality tool
    :type lightfield: LightField
    :param encoded_lightfield: Raw light field matching the codec's raw type
    :type encoded_lightfield: LightField
    :param path: Path to the quality metric reports
    :type path: str
    :param tool_short_name: Short name of the quality tool used
    :type tool_short_name: str
    :param encoded_path: Path to the encoded bitstreams
    :type encoded_path: str
    :param encoded_extension: Extension of the encoded bitstreams
    :type encoded_extension: str
    :param target_rates: Target bitrates to look for
    :type target_rates: List[float]
    :param distortion_name: Quality metric name
    :type distortion_name: str
    :param configuration: Configuration reader
    :type configuration: ConfigurationReader
    :param iteration: RD plot configuration iteration number
    :type iteration: Optional[int]
    :return: Tuple with the list of rates and the list of distortions
    :rtype: Tuple[List[float], List[float]]
    """
    if not is_sample:
        rd_report_path = (
            Path(codec_info["results"])
            / "rd_reports"
            / get_formatted_filename_for_rd_report(lightfield.name, codec_name, iteration)
        )
        if rd_report_path.exists():
            rates, distortions = process_sample_file(
                target_rates=target_rates,
                distortion_name=distortion_name,
                file_path=rd_report_path,
            )
            if rates and distortions:
                print(f"Using existing RD report {rd_report_path}")
                return rates, distortions
            print(f"WARNING: could not reuse RD report {rd_report_path}, recomputing from scratch.")

    # No usable RD report was found: build the R-D curve from scratch.
    return RDCurveFromVMAFLikeReports.read_reports(
        path=path,
        tool_short_name=tool_short_name,
        configuration=configuration,
        codec_name=codec_name,
        encoded_path=encoded_path,
        encoded_extension=encoded_extension,
        lightfield=lightfield,
        encoded_lightfield=encoded_lightfield,
        target_rates=target_rates,
        distortion_name=distortion_name,
    )


def build_rd_curves_for_metric(
    metric: str,
    lightfield: LightField,
    rd_plot_config: Dict[str, Any],
    configuration_reader: ConfigurationReader,
    iteration: Optional[int] = None,
) -> Tuple[List[RDCurveMatplotlibView], Optional[RDCurveMatplotlibView]]:
    """Builds the R-D curves of every codec for a given light field and metric.

    :param metric: Quality metric name
    :type metric: str
    :param lightfield: Light field object
    :type lightfield: LightField
    :param rd_plot_config: Plot configuration with the anchor codec name
    :type rd_plot_config: Dict[str, Any]
    :param configuration_reader: Configuration reader with codec and quality settings
    :type configuration_reader: ConfigurationReader
    :param iteration: RD plot configuration iteration number
    :type iteration: Optional[int]
    :return: Tuple with the list of R-D curves and the anchor curve (if found)
    :rtype: Tuple[List[RDCurveMatplotlibView], Optional[RDCurveMatplotlibView]]
    """
    target_rates = configuration_reader.lightfield_configurations[lightfield.name][
        "target-rates"
    ]
    codecs = configuration_reader["codecs-to-run"]
    sample_codecs = configuration_reader["sample-codecs-to-run"]

    # Combined object
    codecs.update(sample_codecs)

    anchor_name = rd_plot_config.get("anchor", None)
    anchor_curve = None
    rd_curves = []

    unit, used_tool = configuration_reader.get_used_quality_unit_and_tool(metric=metric)
    used_tool_details = configuration_reader["quality"]["wrappers"][used_tool]
    used_tool_short_name = used_tool_details["short_name"]
    used_tool_raw_type = used_tool_details["raw_type"]

    decoded_lightfield_yuv = LightFieldFactory.get_raw_lightfield(
        configuration=configuration_reader,
        lightfield_name=lightfield.name,
        raw_type=used_tool_raw_type,
    )

    for codec_name, codec_info in codecs.items():
        is_sample = codec_name in sample_codecs
        print(f"Building rate-{metric} curve for {codec_name}")

        encoded_lightfield = LightFieldFactory.get_raw_lightfield(
            configuration_reader,
            lightfield_name=lightfield.name,
            raw_type=codec_info["raw_type"].lower(),
        )

        rd_preferences = codec_info["rd_preferences"]
        path = f"{codec_info['results']}/metrics_reports/{used_tool_short_name}" if not is_sample else ""
        encoded_path = f"{codec_info['results']}/{decoded_lightfield_yuv.name}/encoded" if not is_sample else ""
        encoded_extension = f"{codec_info['encoded_extension']}" if not is_sample else ""

        rates, distortions = get_rates_and_distortions_for_codec(
            codec_name=codec_name,
            codec_info=codec_info,
            is_sample=is_sample,
            lightfield=decoded_lightfield_yuv,
            encoded_lightfield=encoded_lightfield,
            path=path,
            tool_short_name=used_tool_short_name,
            encoded_path=encoded_path,
            encoded_extension=encoded_extension,
            target_rates=target_rates,
            distortion_name=metric,
            configuration=configuration_reader,
            iteration=iteration,
        )

        rd_curve = RDCurveMatplotlibView(
            configuration=configuration_reader,
            rd_curve=RDCurve(
                rates=rates,
                rate_unit="bpp",
                distortions=distortions,
                distortion_name=metric,
                distortion_unit=unit,
                codec_name=codec_name,
                title=rd_preferences["title"],
            ),
            color=rd_preferences.get("color"),
            marker=rd_preferences.get("marker"),
        )

        if anchor_name == codec_name:
            anchor_curve = rd_curve

        rd_curves.append(rd_curve)

    return rd_curves, anchor_curve


def generate_bd_report_for_lf_and_metric(
    metric: str,
    lightfield: LightField,
    rd_plot_config: Dict[str, Any],
    configuration_reader: ConfigurationReader,
    iteration: Optional[int] = None,
) -> Optional[Path]:
    """Generates the BD-rate JSON report for a specific light field and metric.

    :param metric: Quality metric name
    :type metric: str
    :param lightfield: Light field object
    :type lightfield: LightField
    :param rd_plot_config: Plot configuration with the anchor codec name
    :type rd_plot_config: Dict[str, Any]
    :param configuration_reader: Configuration reader
    :type configuration_reader: ConfigurationReader
    :param iteration: RD plot configuration iteration number
    :type iteration: Optional[int]
    :return: Path to the created BD-rate JSON report, or None if no anchor is set
    :rtype: Optional[Path]
    """
    anchor_name = rd_plot_config.get("anchor", None)
    if not anchor_name:
        return None

    rd_curves, anchor_curve = build_rd_curves_for_metric(
        metric=metric,
        lightfield=lightfield,
        rd_plot_config=rd_plot_config,
        configuration_reader=configuration_reader,
        iteration=iteration,
    )

    if not anchor_curve:
        print(
            f"WARNING: anchor codec '{anchor_name}' was not found among the codecs "
            f"processed for metric '{metric}'. Make sure '{anchor_name}' is listed "
            "under 'codecs.run' (or 'codecs.examples') in the configuration file, "
            "even if it does not need to be (re)encoded for this run."
        )
        return None

    if not anchor_curve.rd_curve.rate:
        print(
            f"WARNING: anchor codec '{anchor_name}' has no data points for metric "
            f"'{metric}' (its quality metric reports for '{metric}' were not found "
            "on disk). Skipping this metric."
        )
        return None

    test_curves = []
    for rd_curve in rd_curves:
        if rd_curve is anchor_curve:
            continue
        if not rd_curve.rd_curve.rate:
            print(
                f"WARNING: codec '{rd_curve.rd_curve.codec_name}' has no data points "
                f"for metric '{metric}' (its quality metric reports for '{metric}' "
                "were not found on disk). Skipping it for this metric."
            )
            continue
        test_curves.append(rd_curve)

    if not test_curves:
        print(f"WARNING: no codec with data available to compare against '{anchor_name}' for metric '{metric}'.")
        return None

    bd_wrapper = BDWrapper()
    return bd_wrapper.create_json_report(
        anchor=anchor_curve,
        rd_curves=[anchor_curve] + test_curves,
        lightfield=lightfield,
        rd_plot_config=rd_plot_config,
        configuration_reader=configuration_reader,
        iteration=iteration,
    )


def generate_bd_report_for_lf(
    lightfield: LightField,
    rd_plot_config: Dict[str, Any],
    configuration_reader: ConfigurationReader,
    iteration: Optional[int] = None,
) -> int:
    """Generates the BD-rate JSON reports of every metric for a specific light field.

    :param lightfield: Light field object
    :type lightfield: LightField
    :param rd_plot_config: Plot configuration with metrics and anchor codec name
    :type rd_plot_config: Dict[str, Any]
    :param configuration_reader: Configuration reader
    :type configuration_reader: ConfigurationReader
    :param iteration: RD plot configuration iteration number
    :type iteration: Optional[int]
    :return: Number of metrics for which a BD-rate report was actually generated
    :rtype: int
    """
    metrics = rd_plot_config["metrics"]
    generated_reports = 0

    for metric in metrics:
        print(f"Generating BD report for {lightfield.name} ({metric})")
        report_path = generate_bd_report_for_lf_and_metric(
            metric=metric,
            lightfield=lightfield,
            rd_plot_config=rd_plot_config,
            configuration_reader=configuration_reader,
            iteration=iteration,
        )
        if report_path is not None:
            generated_reports += 1

    return generated_reports


def generate_bd_report_for_rd_plot_config(
    rd_plot_config: Dict[str, Any],
    lightfields: List[LightField],
    configuration_reader: ConfigurationReader,
    iteration: Optional[int] = None,
) -> None:
    """Generates the BD-rate reports and summary tables for a single RD plot configuration.

    Creates the per-lightfield BD-rate JSON reports (merging them into a single file
    per anchor) and, when interpolation is configured, the consolidated BD-rate
    tables in the formats configured under "bd_reports".

    :param rd_plot_config: RD plot configuration
    :type rd_plot_config: Dict[str, Any]
    :param lightfields: List of light field objects to process
    :type lightfields: List[LightField]
    :param configuration_reader: Configuration reader
    :type configuration_reader: ConfigurationReader
    :param iteration: RD plot configuration iteration number
    :type iteration: Optional[int]
    :return: None
    :rtype: None
    """
    anchor_name = rd_plot_config.get("anchor", None)
    if not anchor_name:
        return

    generated_reports = 0
    for lightfield in lightfields:
        generated_reports += generate_bd_report_for_lf(
            lightfield=lightfield,
            rd_plot_config=rd_plot_config,
            configuration_reader=configuration_reader,
            iteration=iteration,
        )

    if generated_reports == 0:
        print(
            f"WARNING: no BD-rate report was generated for anchor '{anchor_name}' in "
            "this run, skipping the consolidated BD-rate tables to avoid re-printing "
            "stale data left over from a previous execution."
        )
        return

    if rd_plot_config.get("interpolation", None):
        results_path = Path(configuration_reader["bd_reports"]["bd_results_path"])
        iter_suffix = f"_iter{iteration}" if iteration is not None else ""
        bd_json = results_path / f"bd_report_for_anchor_{anchor_name}{iter_suffix}.json"

        print(f"Generating consolidated BD-rate tables for anchor '{anchor_name}'...")
        BDWrapper.create_bd_rate_tables(
            configuration_reader=configuration_reader,
            report_jsons=[bd_json],
            iteration=iteration,
        )


def main(configuration: ConfigurationReader = None) -> None:
    """Generate BD-rate reports and tables for all light fields.

    Orchestrates the complete BD-rate analysis pipeline, independently from the
    rate-distortion plot generation:
    1. Builds the R-D curve of every codec (reusing existing RD reports when
       available, or building them from scratch otherwise)
    2. Computes the BD-rate/BD-distortion values with respect to the anchor codec
    3. Saves the JSON report(s) and the consolidated BD-rate tables

    Usage: python generate_bd_report.py <configuration.json>

    :param configuration: Configuration reader (read from argv if None)
    :type configuration: ConfigurationReader
    :return: None
    :rtype: None
    """
    if not configuration:
        configuration = read_config_from_argv()

    print("Using the paths from", configuration)

    lightfields = [
        LightFieldFactory.get_lightfield(
            configuration=configuration.lightfield_configurations[name]
        )
        for name in configuration.lightfield_names
    ]

    rd_plot_configs = configuration["rd_plots"]
    configs_size = len(rd_plot_configs)

    for i, rd_plot_config in enumerate(rd_plot_configs, start=1):
        iteration_arg = i if configs_size > 1 else None
        print(f"Generating BD reports for plot configuration {i}/{configs_size}")
        generate_bd_report_for_rd_plot_config(
            rd_plot_config=rd_plot_config,
            lightfields=lightfields,
            configuration_reader=configuration,
            iteration=iteration_arg,
        )


if __name__ == "__main__":
    main()
