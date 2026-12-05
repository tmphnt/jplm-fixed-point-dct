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
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-03-08
 */

#include "JPLMEncoderConfigurationLightfield.h"


LightfieldIOConfiguration
JPLMEncoderConfigurationLightfield::get_lightfield_io_configurations() const {
  // \todo check this constants
  auto dimension = LightfieldDimension<std::size_t>(
      number_of_rows_t, number_of_columns_s, view_height_v, view_width_u);
  auto config = LightfieldIOConfiguration(
      input, dimension, {0, 0, 0, 0}, this->get_number_of_colour_channels());
  return config;
}


CompressionTypeLightField JPLMEncoderConfigurationLightfield::get_type() const {
  return type;
}


CompressionTypeLightField
JPLMEncoderConfigurationLightfield::get_compression_type() const {
  return type;
}


uint32_t JPLMEncoderConfigurationLightfield::get_number_of_rows_t() const {
  return number_of_rows_t;
}


uint32_t JPLMEncoderConfigurationLightfield::get_number_of_columns_s() const {
  return number_of_columns_s;
}


uint32_t JPLMEncoderConfigurationLightfield::get_view_height_v() const {
  return view_height_v;
}


uint32_t JPLMEncoderConfigurationLightfield::get_view_width_u() const {
  return view_width_u;
}


EnumCS JPLMEncoderConfigurationLightfield::get_enum_cs() const {
  return enum_cs;
}


uint16_t JPLMEncoderConfigurationLightfield::get_number_of_colour_channels()
    const {
  return number_of_colour_channels;
}


uint16_t JPLMEncoderConfigurationLightfield::get_number_of_bits_per_colour_component()
    const {
  return number_of_bits_per_colour_component;
}


bool JPLMEncoderConfigurationLightfield::compute_input_lf_hash() const {
  return compute_input_lf_hash_flag;
}