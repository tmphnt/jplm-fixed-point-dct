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

/** \file     JPLMAppEncoderConfigurationLightField.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \author   Pedro Garcia Freitas <pedro.gf@samsung.com>
 *  \date     2020-02-05
 */

#include "App/Encoder/Configuration/JPLMAppEncoderConfigurationLightField.h"

using json = nlohmann::json;
using namespace std;

void JPLMAppEncoderConfigurationLightField::add_options() {
  JPLMAppEncoderConfiguration::add_options();
  this->add_cli_json_option(
      {"--view_height", "-v", "Single-view height dimension. Mandatory.",
          [this](const json &conf) -> std::optional<std::string> {
            if (conf.contains("view_height")) {
              return std::to_string(conf["view_height"].get<uint32_t>());
            }
            if (conf.contains("image_height")) {
              return std::to_string(conf["image_height"].get<uint32_t>());
            }
            return std::nullopt;
          },
          [this](std::string arg) { this->view_height_v = std::stoi(arg); },
          this->current_hierarchy_level});

  this->add_cli_json_option(
      {"--view_width", "-u", "Single-view width dimension. Mandatory.",
          [this](const json &conf) -> std::optional<std::string> {
            if (conf.contains("view_width")) {
              return std::to_string(conf["view_width"].get<uint32_t>());
            }
            if (conf.contains("image_width")) {
              return std::to_string(conf["image_width"].get<uint32_t>());
            }
            return std::nullopt;
          },
          [this](std::string arg) { this->view_width_u = std::stoi(arg); },
          this->current_hierarchy_level});

  this->add_cli_json_option(
      {"--number_of_rows", "-t", "Number of light-field view rows. Mandatory.",
          [this](const json &conf) -> std::optional<std::string> {
            if (conf.contains("number_of_rows")) {
              return std::to_string(conf["number_of_rows"].get<uint32_t>());
            }
            return std::nullopt;
          },
          [this](std::string arg) { this->number_of_rows_t = std::stoi(arg); },
          this->current_hierarchy_level});

  this->add_cli_json_option({"--number_of_columns", "-s",
      "Number of light-field view columns. Mandatory.",
      [this](const json &conf) -> std::optional<std::string> {
        if (conf.contains("number_of_columns")) {
          return std::to_string(conf["number_of_columns"].get<uint32_t>());
        }
        return std::nullopt;
      },
      [this](std::string arg) { this->number_of_columns_s = std::stoi(arg); },
      this->current_hierarchy_level});


  this->add_cli_json_option({"--enum-cs", "-ecs",
      "Enumerated colourspace to be used in the Colour Specification Box. "
      "Currently other methods are not supported. "
      "Available values for EnumCS field: " +
          this->get_valid_enumerated_options_str<EnumCS>(),
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("enum-cs")) {
          return conf["enum-cs"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string v) {
        this->enum_cs = this->parse_enum_option_as<EnumCS>(v);
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "YCbCr_2"; }}});


  //<! \todo check coherence of this with enum cs
  this->add_cli_json_option(
      {"--number-of-colour-channels", "-nc", "Number of colour channels. ",
          [this](const json &conf) -> std::optional<std::string> {
            if (conf.contains("number-of-colour-channels")) {
              return std::to_string(
                  conf["number-of-colour-channels"].get<double>());
            }
            return std::nullopt;
          },
          [this](std::string arg) {
            std::string::size_type sz;
            this->number_of_colour_channels = std::stoi(arg, &sz);
          },
          this->current_hierarchy_level,
          {[this]() -> std::string { return "3"; }}});

    // \todo support distinct number of bits in each channel
    this->add_cli_json_option(
      {"--number-of-bits-per-colour-component", "-nb", "Number of bits per colour component. ",
          [this](const json &conf) -> std::optional<std::string> {
            if (conf.contains("number-of-bits-per-colour-component")) {
              return std::to_string(
                  conf["number-of-bits-per-colour-component"].get<double>());
            }
            return std::nullopt;
          },
          [this](std::string arg) {
            std::string::size_type sz;
            this->number_of_bits_per_colour_component = std::stoi(arg, &sz);
          },
          this->current_hierarchy_level,
          {[this]() -> std::string { return "10"; }}});

  this->add_cli_json_option({"--type", "-T",
      "Light-field codec type (mode). Available options are: " + 
      this->get_valid_enumerated_options_str<CompressionTypeLightField>(),
      [this](const json &conf) -> std::optional<std::string> {
        if (conf.contains("type")) {
          return conf["type"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        auto mode = std::string(arg.size(), ' ');
        std::transform(arg.begin(), arg.end(), mode.begin(),
            [](unsigned char c) { return std::tolower(c); });
        if (mode == "mule") {
          this->type = CompressionTypeLightField::transform_mode;
        } else if (mode == "wasp") {
          this->type = CompressionTypeLightField::prediction_mode;
        } else {
          this->type = this->parse_enum_option_as<CompressionTypeLightField>(mode);
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "transform_mode"; }}});

    
  this->add_cli_json_option({"--show-input-lf-md5sum", "-inmd5",
      "Computes and shows a lightfield-wise md5 checksum. "
      "This will open every view of the LF and, thus, may "
      "take some time to execute. ",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("show-input-lf-md5sum")) {
          return conf["show-input-lf-md5sum"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->compute_input_lf_hash_flag = false;
        } else {
          this->compute_input_lf_hash_flag = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});

}


/**
 * @brief      Constructs a new instance. (protected)
 *
 * @param[in]  argc   The count of arguments
 * @param      argv   The arguments array
 * @param[in]  level  The level
 */
JPLMAppEncoderConfigurationLightField::JPLMAppEncoderConfigurationLightField(
    int argc, char **argv, std::size_t level)
    : JPLMEncoderConfiguration(), JPLMAppEncoderConfiguration(argc, argv, level) {
  this->message = "Options for Part 2, Light Field ( -p,--part 2 ): ";
}


JPLMAppEncoderConfigurationLightField::JPLMAppEncoderConfigurationLightField(
    int argc, char **argv)
    : JPLMAppEncoderConfigurationLightField(argc, argv,
          JPLMAppEncoderConfigurationLightField::current_hierarchy_level) {
  this->init(argc, argv);
}


/**
 * \todo      check if it was created with wrong params, if so, uses a default
 */
void JPLMAppEncoderConfigurationLightField::check_inconsistencies() {
  if (part != JpegPlenoPart::LightField) {
    this->part = JpegPlenoPart::LightField;
    std::cout << "Inconsistent configuration. Jpeg Pleno Part was set to "
              << static_cast<int>(part)
              << ". Using Part 2 (Light Field) as default" << std::endl;
  }
  if ((type != CompressionTypeLightField::transform_mode) &&
      (type != CompressionTypeLightField::prediction_mode)) {
    std::cout << "Inconsistent configuration. Compression type was set to "
              << static_cast<int>(type) << ". Using transform mode as default"
              << std::endl;
    this->type = CompressionTypeLightField::transform_mode;
  }
}
