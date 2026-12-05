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

/** \file     Report4DTransformMode.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-11-18
 */

#ifndef JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_REPORT_4D_TRANSFORM_MODE_H
#define JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_REPORT_4D_TRANSFORM_MODE_H

#include <inttypes.h>
#include <cstdlib>
#include <vector>

#include "CppConsoleTable/CppConsoleTable.hpp"
#include "nlohmann/json.hpp"

#include "Lib/Utils/Image/ImageChannelUtils.h"
#include "Lib/Part2/Encoder/TransformMode/JPLMEncoderConfigurationLightField4DTransformMode.h"

class Report4DTransformMode {

public:
    //initialize
    const JPLMEncoderConfigurationLightField4DTransformMode& encoder_configuration;
    std::size_t number_of_channels;
    std::size_t number_of_pels;
    std::size_t number_of_4d_blocks;
    double bpp;

    //updated while running
    std::vector<std::tuple<uint32_t, std::size_t, double>> rd_per_4d_block;//channel, bytes, sse

    //updated after running (maybe on delete?)
    //vectors for channel values
    std::vector<std::size_t> bytes_per_channel;
    std::vector<double> sse_per_channel;
    std::vector<double> mse_per_channel;
    std::vector<double> psnr_per_channel;
    std::vector<double> bpp_per_channel_after_encoding;
    double total_mse = 0.0;
    double total_bpp = 0.0;
    double total_bytes = 0.0;
    std::size_t jpl_file_size = 0;


    Report4DTransformMode(const JPLMEncoderConfigurationLightField4DTransformMode & encoder_configuration,
                          std::size_t number_of_channels, 
                          std::size_t number_of_pels,
                          std::size_t number_of_4d_blocks,
                          double bpp) :
        encoder_configuration(encoder_configuration),
        number_of_channels(number_of_channels),
        number_of_pels(number_of_pels),
        number_of_4d_blocks(number_of_4d_blocks), 
        bpp(bpp), rd_per_4d_block(number_of_4d_blocks) {
    }


    void add_rd_cost(const std::tuple<uint32_t, std::size_t, double>& rd_cost, std::size_t index) {
        rd_per_4d_block[index] = rd_cost;
    }



    void compute_channel_estimates() {
        //<! Accumulates the total number of encoded bytes of each channel. Does not include header information.
        bytes_per_channel = std::vector<std::size_t>(number_of_channels, 0);
        sse_per_channel = std::vector<double>(number_of_channels, 0.0);

        for (auto&& [channel, n_bytes, sse]: this->rd_per_4d_block) {
            bytes_per_channel[channel] += n_bytes;
            sse_per_channel[channel]   += sse;
        }
    }


    void compute_total_estimates() {
        psnr_per_channel = std::vector<double>(number_of_channels, 0.0);
        mse_per_channel = std::vector<double>(number_of_channels, 0.0);
        bpp_per_channel_after_encoding = std::vector<double>(number_of_channels, 0.0);

        for (auto i = decltype(number_of_channels){0}; i < number_of_channels;
         ++i) {
            double mse = sse_per_channel.at(i) / static_cast<double>(number_of_pels);
            mse_per_channel[i]=mse;
            psnr_per_channel[i]=ImageChannelUtils::get_peak_signal_to_noise_ratio(bpp, mse);
            double bytes = bytes_per_channel.at(i);
            total_bytes+=bytes;
            double bpp_per_channel_after_encoding_value =
                (bytes * 8.0) / static_cast<double>(number_of_pels);

            total_mse += mse;
            total_bpp += bpp_per_channel_after_encoding_value;
            bpp_per_channel_after_encoding[i] = bpp_per_channel_after_encoding_value;
        }

        total_mse /= number_of_channels;
    }


    void update_report() {
        compute_channel_estimates();
        compute_total_estimates();
    }


    void set_jpl_file_size(std::size_t size) {
        this->jpl_file_size = size;
    }

};


class Report4DTransformModeJson {
    public:
        void show_report(const Report4DTransformMode& report) {
            nlohmann::ordered_json json_report;
            json_report["lambda"] = report.encoder_configuration.get_lambda();
            std::fstream fs_report;
            fs_report.open(report.encoder_configuration.get_output_json_filename(), std::fstream::out | std::fstream::trunc);
            fs_report << json_report.dump(4);
            fs_report.close();
        }
};


class Report4DTransformModeTerminal {
    private:
        samilton::ConsoleTable get_console_table() {
            samilton::ConsoleTable table(1, 1, samilton::Alignment::centre);
            samilton::ConsoleTable::TableChars chars;
            chars.topDownSimple = '\0';
            chars.leftSeparation = '\0';
            chars.centreSeparation = '\0';
            chars.downLeft = '\0';
            chars.downRight = '\0';
            chars.leftRightSimple = '\0';
            chars.rightSeparation = '\0';
            chars.topLeft = '\0';
            chars.topRight = '\0';
            chars.topSeparation = '\0';
            chars.downSeparation = '\0';
            table.setTableChars(chars);
            return table;
        }


    public:
        void show_report(const Report4DTransformMode& report) {
            std::cout << "\n############### Estimated error ###############\n";
            auto table = get_console_table();
            auto line = 0;
            table[line++][0](samilton::Alignment::right) = "Channel: ";
            table[line++][0](samilton::Alignment::right) = "Est. MSE: ";
            table[line++][0](samilton::Alignment::right) = "Est. PSNR (dB): ";
            table[line++][0](samilton::Alignment::right) = "Total bytes: ";
            table[line++][0](samilton::Alignment::right) = "bits per sample: ";

            for (auto i = decltype(report.number_of_channels){0}; i < report.number_of_channels;
                ++i) {
                line = 0;
                table[line++][i + 1] = i;
                table[line++][i + 1] = report.mse_per_channel.at(i);
                table[line++][i + 1] = report.psnr_per_channel.at(i);
                table[line++][i + 1] = report.bytes_per_channel.at(i);
                table[line++][i + 1] = report.bpp_per_channel_after_encoding.at(i);
            }

            std::cout << table;
            std::cout << "\n###############################################\n\n";

            double lambda_value = report.encoder_configuration.get_lambda();
            int int_digits = (lambda_value == 0) ? 1 : static_cast<int>(std::log10(std::fabs(lambda_value))) + 1;
            int total_precision = int_digits + 10;
    
            std::cout << "Used lambda:  " 
                      << std::setprecision(total_precision) << std::defaultfloat
                      << lambda_value << '\n';

            std::cout << "Encoded rate: " << (report.jpl_file_size * 8.0) / static_cast<double>(report.number_of_pels)
                      << " bpp\n";
        }
};


#endif  // JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_REPORT_4D_TRANSFORM_MODE_H