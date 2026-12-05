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

/** \file     JPLMAppConfiguration.cpp
 *  \brief    Implements JPLMAppCOnfiguration
 *  \details
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Pedro Garcia Freitas <pedro.gf@samsung.com>
 *  \date     2025-11-18
 */

#include "App/Common/Configuration/JPLMAppConfiguration.h"


void JPLMAppConfiguration::add_options() {
  BasicConfiguration::add_options();

  this->add_cli_json_option(
      {"--verbose", "-ve", "Shows verbose output during execution.",
          [this](const nlohmann::json &conf) -> std::optional<std::string> {
            if (conf.contains("verbose")) {
              return conf["verbose"].get<std::string>();
            }
            return std::nullopt;
          },
          [this](std::string arg) {
            if (arg == "false") {
              this->verbose_flag = false;
            } else {
              this->verbose_flag = true;
            }
          },
          this->current_hierarchy_level,
          {[this]() -> std::string { return "false"; }}});

  auto help_message = std::string(
      "Shows the total elapsed time in seconds (wall time) measured by using "
      "std::chronos. Notice that the actual execution time may be different.");
#ifdef __unix__
  help_message +=
      " If UNIX, also includes user time (ms) and max memory usage (kbytes).";
#endif
  help_message +=
      " This is the last report that will be shown after the execution.";

  this->add_cli_json_option({"--show-runtime-statistics", "-time", help_message,
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("show-runtime-statistics")) {
          return conf["show-runtime-statistics"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->show_runtime_statistics_flag = false;
        } else {
          this->show_runtime_statistics_flag = true;
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});

  this->add_cli_json_option({"--show-progress-bar", "-progress",
      "Enables the display of a progress bar showing the percentage of "
      "completion, run time and expected finishing time.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        if (conf.contains("show-progress-bar")) {
          return conf["show-progress-bar"].get<std::string>();
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        if (arg == "false") {
          this->show_progress_bar_flag = false;
        } else {
          this->show_progress_bar_flag = true;
          // this->add_progress_callback(make_progress_bar_callback(pbar));
        }
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "false"; }}});


  this->add_cli_json_option({"--number-of-threads", "-threads",
      "Sets the number of threads that can be used for parallel execution. "
      "Currently, setting this number to be > 1 disables the progress bar.",
      [this](const nlohmann::json &conf) -> std::optional<std::string> {
        try {
          return std::to_string(conf.at("number-of-threads")
                                    .get<uint32_t>());
        } catch (nlohmann::json::out_of_range &e) {
        }
        return std::nullopt;
      },
      [this](std::string arg) {
        this->number_of_threads =
            static_cast<uint32_t>(std::stoul(arg));
      },
      this->current_hierarchy_level,
      {[this]() -> std::string { return "1"; }}});


  this->add_cli_json_option({"--output_json", "-oj",
        "JSON filename to output the report into. ",
        [this](const nlohmann::json &conf) -> std::optional<std::string> {
          if (conf.contains("output_json")) {
            return conf["output_json"].get<std::string>();
          }
          return std::nullopt;
        },
        [this](std::string v) { this->output_json_report = v; },
        this->current_hierarchy_level});
      
}


JPLMAppConfiguration::JPLMAppConfiguration(int argc, char **argv)
    : JPLMAppConfiguration(
          argc, argv, JPLMAppConfiguration::current_hierarchy_level) {
  this->init(argc, argv);
}


JPLMAppConfiguration::JPLMAppConfiguration(int argc, char **argv, std::size_t level)
    : BasicConfiguration(argc, argv, level) {
}
