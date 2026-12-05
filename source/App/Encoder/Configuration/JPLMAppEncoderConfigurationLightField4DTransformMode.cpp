/* The copyright in this software is being made available under the BSD
 * License, included below. This software may be subject to other third party
 * and contributor rights, including patent rights, and no such rights are
 * granted under this license.
 *
 * Copyright (c) 2010-2020, ITU/ISO/IEC
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *  * Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 *  * Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 *  * Neither the name of the ITU/ISO/IEC nor the names of its contributors may
 *    be used to endorse or promote products derived from this software without
 *    specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS
 * BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF
 * THE POSSIBILITY OF SUCH DAMAGE.
 */

/** \file     JPLMAppEncoderConfigurationLightField4DTransformMode.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Pedro Garcia Freitas <pedro.gf@samsung.com>
 *  \date     2025-03-08
 */


#include "App/Encoder/Configuration/JPLMAppEncoderConfigurationLightField4DTransformMode.h"
#include "Lib/Part2/Common/TransformMode/FixedPointDCT4D.h"


void JPLMAppEncoderConfigurationLightField4DTransformMode::add_options() {
  /**
   * Runs the method to add options of the base class
   * \todo Add a tutorial explaining this point
   */
  JPLMAppEncoderConfigurationLightField::add_options();

  this->add_cli_json_option({"--transform_size_maximum_inter_view_vertical",
      "-TNIv", "Maximum 4D transform size in inter-view vertical direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("maximum")
                                    .at("inter-view")
                                    .at("vertical")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->maximal_transform_size_inter_view_vertical_t =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "11"; }}});

      
  this->add_cli_json_option({"--transform_size_maximum_inter_view_horizontal",
      "-TMIh", "Maximum 4D transform size in inter-view horizontal direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("maximum")
                                    .at("inter-view")
                                    .at("horizontal")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->maximal_transform_size_inter_view_horizontal_s =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "11"; }}});


  this->add_cli_json_option({"--transform_size_maximum_intra_view_vertical",
      "-TMiv", "Maximum 4D transform size in intra-view vertical direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("maximum")
                                    .at("intra-view")
                                    .at("vertical")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->maximal_transform_size_intra_view_vertical_v =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "64"; }}});


  this->add_cli_json_option({"--transform_size_maximum_intra_view_horizontal",
      "-TMih", "Maximum 4D transform size in intra-view horizontal direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("maximum")
                                    .at("intra-view")
                                    .at("horizontal")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->maximal_transform_size_intra_view_horizontal_u =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "64"; }}});


  this->add_cli_json_option({"--transform_size_minimum_inter_view_vertical",
      "-TmIv", "Minimum 4D transform size in inter-view vertical direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("minimum")
                                    .at("inter-view")
                                    .at("vertical")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->minimal_transform_size_inter_view_vertical_t =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "11"; }}});


  this->add_cli_json_option({"--transform_size_minimum_inter_view_horizontal",
      "-TmIh", "Minimum 4D transform size in inter-view horizontal direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("minimum")
                                    .at("inter-view")
                                    .at("horizontal")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->minimal_transform_size_inter_view_horizontal_s =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "11"; }}});
      

  this->add_cli_json_option({"--transform_size_minimum_intra_view_vertical",
      "-Tmiv", "Minimum 4D transform size in intra-view vertical direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("minimum")
                                    .at("intra-view")
                                    .at("vertical")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->minimal_transform_size_intra_view_vertical_v =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "4"; }}});


  this->add_cli_json_option({"--transform_size_minimum_intra_view_horizontal",
      "-Tmih", "Minimum 4D transform size in intra-view horizontal direction.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("transform_size")
                                    .at("minimum")
                                    .at("intra-view")
                                    .at("horizontal")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->minimal_transform_size_intra_view_horizontal_u =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "4"; }}});

  
  //!\todo do we need to add any restriction on the maximum value?
  this->add_cli_json_option({"--maximum-bitplane",
      "-maxbp", "Maximum bit plane. Use this parameter with care, as it"
                " may generate images without some of the bitplanes. ", //!\todo improve this description
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          if (conf.contains("maximum-bitplane")) {
            return std::to_string(conf["maximum-bitplane"].get<uint8_t>());
          }
        } catch (nlohmann::json::out_of_range &e) {
          //!\todo implement the exception handling
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->maximum_bit_plane =
            static_cast<uint8_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "30"; }}});


    this->add_cli_json_option({"--force-max-bitplane", "-fmaxbp",
      "Forces the adoption of --maximum-bitplane value. "
      "If not used, the encoder will decide on the maximum bitplane values."
      "This flag is used for testing. ",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("force-max-bitplane")) {
          return conf["force-max-bitplane"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->forced_max_bitplanes = false;
        } else {
          this->forced_max_bitplanes = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});   


  this->add_cli_json_option({"--border_policy", "-B",
      "Policy to treat border blocks, i.e., the blocks ranging outside "
      "the 4D limits of the light field. Available options are: " +
      this->get_valid_enumerated_options_str<BorderBlocksPolicy>(),
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("border_policy")) {
          return conf["border_policy"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        std::transform(arg.begin(), arg.end(), arg.begin(),
            [](unsigned char c) { return std::tolower(c); });
          this->border_policy = this->parse_enum_option_as<BorderBlocksPolicy>(arg);
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "truncate"; }}});


  this->add_cli_json_option({"--fixed_point_fractional_bits", "-fpf",
      "Fractional bits of the fixed-point forward 4D DCT, 1 to 18 (0 = floating point, the default). "
      "Works with any block size. The decoder is not affected.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("fixed_point_fractional_bits")) {
          return std::to_string(conf["fixed_point_fractional_bits"].get<int>());
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        const int f = std::stoi(arg);
        if (f < 0 || f > FixedPointDCT4D::max_fractional_bits) {
          throw std::invalid_argument("--fixed_point_fractional_bits must be in [0, 18]");
        }
        this->fixed_point_fractional_bits = f;
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "0"; }}});


  this->add_cli_json_option({"--padding_computation", "-pc",
      "Computation of the padding of Shen with interlacing: steps (padding, interlacing and N-point DCT) or composite (a single K x K matrix per size). Both give the same coefficients up to rounding.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("padding_computation")) {
          return conf["padding_computation"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        std::transform(arg.begin(), arg.end(), arg.begin(),
            [](unsigned char c) { return std::tolower(c); });
        if (arg != "steps" && arg != "composite") {
          throw std::invalid_argument("--padding_computation must be steps or composite");
        }
        this->composite_padding = (arg == "composite");
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "steps"; }}});


  this->add_cli_json_option({"--lambda", "-l",
      "Lagrangian multiplier used in the RDO process of 4D Transform "
      "mode (floating point value).",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("lambda")) {
          return std::to_string(conf["lambda"].get<double>());
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        std::string::size_type sz;
        this->lambda = std::stod(arg, &sz);
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "1000.0"; }}});


  this->add_cli_json_option({"--show-error-estimate", "-errorest",
      "Shows error estimates computed during RDO. Although close to the real "
      "error figures, they are only estimates (do not account for rounding "
      "errors in the inverse transform, for instance). For proper error "
      "reports, please decode the generated file and use the provided external "
      "tool.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("show-error-estimate")) {
          return conf["show-error-estimate"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->show_estimated_error_flag = false;
        } else {
          this->show_estimated_error_flag = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});


    this->add_cli_json_option({"--colour_component_scaling",
      "-scc", "Global scaling factor used for a colour component. "
      "If passed as a double value (e.g. -scc 2.0), the passed value will be adopted for all colour components. "
      "Otherwise, if passed as a map (e.g. -scc \\{\\\"0\\\":2.0,\\\"2\\\":1.5\\}), the map will be parsed and the "
      "values for each colour channel will be used. In the last example, the encoder will use 2.0 for the colour "
      "component with index 0, 1.5 for the colour component with index 2, and the default scaling value of 1.0 "
      "for every remaining colour component. Also, notice that escape character (backslash) is mandatory when "
      "using the CLI, and no spaces are allowed in the parameter value.", //todo: check if parameter is the correct name
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("colour_component_scaling")) {
          return conf.at("colour_component_scaling").dump();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->parse_scaling_factor_for_colour_component(arg);
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "1.0"; }}});


  this->add_cli_json_option({"--insert-codestream-pointer-set", "-pnt",
      "Inserts a codestream pointer set marker segment before the first 4D "
      "block. This enables the encoder to know where each 4D block starts. ",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("insert-codestream-pointer-set")) {
          return conf["insert-codestream-pointer-set"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->insert_codestream_pointer_set_flag = false;
        } else {
          this->insert_codestream_pointer_set_flag = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});

  this->add_cli_json_option({"--auto-codestream-pointer-set", "-auto-pnt",
      "Automatically decides if parallel decoding requires a codestream pointer set "
      "marker segment (PNT) to be inserted before the first 4D block. If enabled and the "
      "number of SOB marker segments is larger than the number of 4D blocks, the PNT is "
      "inserted in the codestream. Otherwise, the PNT is not inserted.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("auto-codestream-pointer-set")) {
          return conf["auto-codestream-pointer-set"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->auto_codestream_pointer_set_flag = false;
        } else {
          this->auto_codestream_pointer_set_flag = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});
}


JPLMAppEncoderConfigurationLightField4DTransformMode::
    JPLMAppEncoderConfigurationLightField4DTransformMode(
        int argc, char **argv, std::size_t level)
    : JPLMEncoderConfigurationLightField4DTransformMode(),
      JPLMAppEncoderConfigurationLightField(argc, argv, level) {
  this->message = "* Options for Transform mode ( -T,--type=0 ):";
}


JPLMAppEncoderConfigurationLightField4DTransformMode::
    JPLMAppEncoderConfigurationLightField4DTransformMode(int argc, char **argv)
    : JPLMAppEncoderConfigurationLightField4DTransformMode(argc, argv,
          JPLMAppEncoderConfigurationLightField4DTransformMode::
              current_hierarchy_level) {
  this->init(argc, argv);
  init_transform_size();  //<! \todo check if this may bring problems when this class is derived
}


void JPLMAppEncoderConfigurationLightField4DTransformMode::
    parse_scaling_factor_for_colour_component(std::string arg) {
      try {
        double scc_as_double = std::stod(arg);
        default_scaling_factor_for_colour_component = scc_as_double;
      } catch (...) {
        default_scaling_factor_for_colour_component = 1.0;
        scaling_factor_for_colour_component_map = nlohmann::json::parse(arg);
      }
}
