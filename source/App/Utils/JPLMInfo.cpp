/* The copyright in this software is being made available under the BSD
 * License, included below. This software may be subject to other third party
 * and contributor rights, including patent rights, and no such rights are
 * granted under this license.
 *
 * Copyright (c) 2010-2019, ITU/ISO/IEC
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

/** \file     JPLMInfo.cpp
 *  \brief
 *  \details
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2023-02-03
 */

#include <cstdlib>
#include <string>
#include <filesystem>
#include "Lib/Common/JPLMAppDecoderConfigurationFactory.h"
#include "Lib/Part1/Decoder/JPLFileFromStream.h"
#include "Lib/Utils/Stats/RunTimeStatistics.h"
#include "Lib/Common/JPLMAppDecoderConfiguration.h"
#include "Lib/Part1/Common/Boxes/JpegPlenoCodestreamBox.h"
#include "Lib/Part1/Common/JPLMCodec.h"
#include "JPLM4DTransformModeLightFieldInfoDecoder.h"
#include "nlohmann/json.hpp"



// \todo after implementing the maybe_unused attributes MUST be removed
std::unique_ptr<JPLMCodec> get_hologram_info_decoder(
    [[maybe_unused]] std::shared_ptr<JPLFile> jpl_file,
    [[maybe_unused]] const std::unique_ptr<JpegPlenoCodestreamBox> &codestream,
    [[maybe_unused]] const std::string &output_filename,
    [[maybe_unused]] std::shared_ptr<JPLMAppDecoderConfiguration> configuration) {
  throw JPLMCommonExceptions::NotImplementedException(
      "get_hologram_info_decoder(): "
      "JpegPlenoCodestreamBoxTypes::Hologram");
}


// \todo after implementing the maybe_unused attributes MUST be removed
std::unique_ptr<JPLMCodec> get_point_cloud_info_decoder(
    [[maybe_unused]] std::shared_ptr<JPLFile> jpl_file,
    [[maybe_unused]] const std::unique_ptr<JpegPlenoCodestreamBox> &codestream,
    [[maybe_unused]] const std::string &output_filename,
    [[maybe_unused]] std::shared_ptr<JPLMAppDecoderConfiguration> configuration) {
  throw JPLMCommonExceptions::NotImplementedException(
      "get_point_cloud_info_decoder(): "
      "JpegPlenoCodestreamBoxTypes::PointCloud");
}


std::unique_ptr<JPLMCodec> get_lightfield_info_decoder(
    std::shared_ptr<JPLFile> jpl_file,
    const std::unique_ptr<JpegPlenoCodestreamBox> &codestream,
    const std::string &output_filename,
    std::shared_ptr<JPLMAppDecoderConfiguration> configuration) {
  const auto &codestream_as_part2 =
      static_cast<JpegPlenoLightFieldBox &>(*codestream);
  // const auto& contiguous = codestream_as_part2.get_ref_to_contents().get_ref_to_contiguous_codestream_box();
  const auto mode = codestream_as_part2.get_ref_to_contents()
                        .get_ref_to_light_field_header_box()
                        .get_ref_to_contents()
                        .get_ref_to_light_field_header_box()
                        .get_ref_to_contents()
                        .get_compression_type();
  if (mode == CompressionTypeLightField::transform_mode) {
    return std::make_unique<JPLM4DTransformModeLightFieldInfoDecoder<uint16_t>>(
        jpl_file, codestream_as_part2, output_filename, configuration);
  }
  //else
  throw JPLMConfigurationExceptions::UnsuportedPredictionMode();
}

/**
 * @brief      Gets the all the info decoders available to decode codestreams in the jpl file.
 *
 * @param[in]  jpl_file         The jpl file
 * @param[in]  output_filename  The output filename
 * @param[in]  configuration    The configuration
 *
 * @return     The info decoders.
 */
std::vector<std::unique_ptr<JPLMCodec>> get_info_decoders(
    std::shared_ptr<JPLFile> jpl_file, const std::string &output_filename,
    std::shared_ptr<JPLMAppDecoderConfiguration> configuration) {
  if (!jpl_file->has_codestream()) {
    //<! \todo throw
    std::cerr << "The input jpl file has no codestream" << std::endl;
  }

  auto decoders = std::vector<std::unique_ptr<JPLMCodec>>();
  auto &codestreams = jpl_file->get_reference_to_codestreams();
  for (const auto &codestream : codestreams) {
    switch (codestream->get_type()) {
      case JpegPlenoCodestreamBoxTypes::LightField: {
        try {
          decoders.push_back(get_lightfield_info_decoder(
              jpl_file, codestream, output_filename, configuration));
        } catch (const std::exception &e) {
          std::cerr
              << "Found a lightfield codestream in the file, but an exception "
                 "was thrown when creating the decoder. The exception was: "
              << e.what() << std::endl;
        }
        break;
      }
      case JpegPlenoCodestreamBoxTypes::PointCloud: {
        try {
          decoders.push_back(get_point_cloud_info_decoder(
              jpl_file, codestream, output_filename, configuration));
        } catch (const std::exception &e) {
          std::cerr
              << "Found a point cloud codestream in the file, but an exception "
                 "was thrown when creating the decoder. The exception was: "
              << e.what() << std::endl;
        }
        break;
      }
      case JpegPlenoCodestreamBoxTypes::Hologram: {
        try {
          decoders.push_back(get_hologram_info_decoder(
              jpl_file, codestream, output_filename, configuration));
        } catch (const std::exception &e) {
          std::cerr
              << "Found a hologram codestream in the file, but an exception "
                 "was thrown when creating the decoder. The exception was: "
              << e.what() << std::endl;
        }
        break;
      }
      default: {
        std::cerr << "Other type detected. Part 1 only defines 3 types. The "
                     "current codestream will be ignored and no "
                     "encoder will be executed for such a part."
                  << std::endl;
        // throw JPLMConfigurationExceptions::UndefinedPartException();
      }
    }
  }
  return decoders;
}


class JPLMDecoderInfoConfiguration : public JPLMAppDecoderConfiguration {
  protected:
    std::string output_json; 
  public:
    JPLMDecoderInfoConfiguration(int argc, char **argv):
    JPLMAppDecoderConfiguration(argc, argv, 0) {
      this->executable_name = "jplm_info";
      this->message = "JPLM Stream info tool\nUsage: " + this->executable_name + " [OPTIONS]\nOptions: ";
      this->init(argc, argv);
    }

    virtual void add_options() override {
      JPLMAppDecoderConfiguration::add_options();
      
      const auto& output_option = CLIOption({"--output", "-o","",nullptr,0});
      auto& options = this->cli_options;

      auto e = std::find(options.begin(), options.end(), output_option);
      if (e != options.end()) {
          options.erase(e);
      }

      // the decoder writes the header of all pgx files.
      // this creates a temporary path for them under the
      // systems temp folder
      namespace fs = std::filesystem;
      const auto& output_path = fs::temp_directory_path()/fs::path("temp_jplm_info_decoder");
      fs::create_directories(output_path);
      this->output = output_path;

      add_cli_json_option({"--output_json", "-oj",
        "JSON filename to output the report into. ",
        [this](const nlohmann::json &conf) -> std::optional<std::string> {
          if (conf.contains("output_json")) {
            return conf["output_json"].get<std::string>();
          }
          return std::nullopt;
        },
        [this](std::string v) { this->output_json = v; },
        0});
    }

    const auto& get_output_json_filename() {
      return output_json;
    }
};

std::shared_ptr<JPLMDecoderInfoConfiguration> get_configuration(
    int argc, const char** argv) {
  auto basic_config = std::make_shared<JPLMDecoderInfoConfiguration>(
      argc, const_cast<char**>(argv));
  if (basic_config->is_help_mode()) {
    exit(0);
  }
  return basic_config;
}

int main(int argc, char const* argv[]) {

  auto run_time_statistics = RunTimeStatistics();

  auto configuration = get_configuration(argc, argv);

  if (configuration->is_verbose()) {
    std::cout << "JPEG Pleno Model (JPLM) Info Decoder. \nVerbose mode \"on\"\n";
    std::cout << "Input: " << configuration->get_input_filename() << '\n';
  }

  auto jpl_file =
      std::make_shared<JPLFileFromStream>(configuration->get_input_filename());


  // std::shared_ptr<nlohmann::ordered_json> json_report;

  nlohmann::ordered_json json_report;
  json_report["input"] = configuration->get_input_filename();
  json_report["has_thumbnail"] = jpl_file->has_thumbnail();
  json_report["number_of_codestreams"] = jpl_file->number_of_codestreams();
  json_report["size"] = jpl_file->size();

  const auto& codestreams = jpl_file->get_reference_to_codestreams();

  auto info_decoders = get_info_decoders(
      jpl_file, configuration->get_output_filename(), configuration);  

  auto current_codestream_counter = 0;
  for (auto& info_decoder : info_decoders) {
    info_decoder->run();
    //\todo improve the code to iterate over a zip of codestreams and info_decoders
    const auto& current_codestream = codestreams[current_codestream_counter]; 
    auto decoder_reporter = dynamic_cast<JPLMDecoderReporter*>(info_decoder.get());

    nlohmann::ordered_json current_codestream_report = decoder_reporter->get_report();
    current_codestream_report["size"] = current_codestream->size();
    json_report["codestream_"+std::to_string(current_codestream_counter++)] = current_codestream_report;

  }

  std::fstream report;

  //configuration.get_output_json_filename()

  report.open(configuration->get_output_json_filename(), std::fstream::out | std::fstream::trunc);
  report << json_report.dump(4);
  report.close();

  if (configuration->show_runtime_statistics()) {
    run_time_statistics.show_statistics();
  }

    

  // std::cout << json_report << std::endl;

  exit(EXIT_SUCCESS);
}