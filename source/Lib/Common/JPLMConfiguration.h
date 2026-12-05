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

/** \file     JPLMAppConfiguration.h
 *  \brief    General configuration data object
 *  \details  JPLMConfiguration is the most basic abstraction of configuration
 *            data object for being used by the JPLM Encoder and Decoders. It
 *            contains only the input and output paths extracted from the
 *            command line interface. All configuration objects are derived
 *            from JPLMConfiguration.
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Pedro Garcia Freitas <pedro.gf@samsung.com>
 *  \date     2025-03-08
 */
#ifndef JPLM_JPLMConfiguration_H
#define JPLM_JPLMConfiguration_H

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>

#include "Lib/Common/JPEGPlenoPart.h"
#include "Lib/Common/ProgressCallback.h"


class JPLMConfiguration {
  protected:
    bool verbose_flag = false;
    std::string input = "";
    std::string output = "";
    std::string output_json_report = "";
    bool show_runtime_statistics_flag = false;
    bool show_progress_bar_flag = false;
    uint32_t number_of_threads = 1;
    std::vector<ProgressCallback> progress_callbacks = {};

  public:
    bool is_verbose() const {
      return verbose_flag;
    }


    const std::string &get_input_filename() const {
      return input;
    }
  
  
    const std::string &get_output_filename() const {
      return output;
    }
    
    
    const std::string &get_output_json_filename() const {
      return output_json_report;
    }


    const uint32_t &get_number_of_threads() const {
      return number_of_threads;
    }


    void set_number_of_threads(const uint32_t& number_of_threads) {
      this->number_of_threads = number_of_threads;
    }
    

    bool show_runtime_statistics() const {
      return show_runtime_statistics_flag;
    }


    bool show_progress_bar() const {
      return show_progress_bar_flag;
    }


    const std::vector<ProgressCallback>& get_callbacks() const {
      return progress_callbacks;
    }

    
    void add_progress_callback(ProgressCallback progress_callback) {
      progress_callbacks.push_back(progress_callback);
    }

};

#endif  //JPLM_JPLMConfiguration_H