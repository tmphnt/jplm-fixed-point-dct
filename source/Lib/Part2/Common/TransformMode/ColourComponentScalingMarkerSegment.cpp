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

/** \file     ColourComponentScalingMarkerSegment.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Pedro Garcia Freitas <pedro.gf@samsung.com>
 *  \date     2024-03-17
 */
#include "Lib/Part2/Common/TransformMode/ColourComponentScalingMarkerSegment.h"
#include <bitset>

ColourComponentScalingMarkerSegment::ColourComponentScalingMarkerSegment(
    bool has_more_than_256_colour_components,
    std::size_t colour_component_index, uint16_t Spscc)
    : more_than_256_colour_components(has_more_than_256_colour_components),
      colour_component(has_more_than_256_colour_components
                           ? std::variant<uint8_t, uint16_t>(
                                 static_cast<uint16_t>(colour_component_index))
                           : std::variant<uint8_t, uint16_t>(
                                 static_cast<uint8_t>(colour_component_index))),
      exponent(get_exponent_from_Spscc(Spscc)),
      mantissa(get_mantissa_from_Spscc(Spscc)) {
}


ColourComponentScalingMarkerSegment::ColourComponentScalingMarkerSegment(
    std::size_t NC, std::size_t colour_component_index, uint16_t Spscc)
    : ColourComponentScalingMarkerSegment(
          NC > 256 ? true : false, colour_component_index, Spscc) {
}


ColourComponentScalingMarkerSegment::ColourComponentScalingMarkerSegment(
    std::size_t NC, std::size_t colour_component_index, double desired_scaling_factor)
    : ColourComponentScalingMarkerSegment(
      NC, colour_component_index, get_Spscc_from_double(desired_scaling_factor)
    ) {
}


uint16_t ColourComponentScalingMarkerSegment::get_Spscc_from_double(double desired_scaling_factor) const {
  int exp;
  auto remainder = std::frexp(desired_scaling_factor, &exp);
  remainder*=2.0;
  --exp;

  // \todo check if exp is within allowed range
  uint16_t scaled_mantissa = int(remainder*(std::pow(2.0,11))) & 0x7FF;
  return get_Spscc_from_exponent_and_mantissa(exp+16, scaled_mantissa);
}


uint8_t ColourComponentScalingMarkerSegment::get_exponent() const {
  return exponent;
}


uint16_t ColourComponentScalingMarkerSegment::get_mantissa() const {
  return mantissa;
}


std::variant<uint8_t, uint16_t>
ColourComponentScalingMarkerSegment::get_colour_component_index() const {
  return colour_component;
}


bool ColourComponentScalingMarkerSegment::
    has_more_than_256_colour_components() const {
  return more_than_256_colour_components;
}


double ColourComponentScalingMarkerSegment::get_scaling_factor_from_exponent_and_mantissa(uint8_t exponent, uint16_t mantissa) const {
  return std::ldexp((static_cast<double>(mantissa)/std::pow(2.0, 11))+1.0, exponent - 16.0);
}


double ColourComponentScalingMarkerSegment::get_scaling_factor() const {
  return this->get_scaling_factor_from_exponent_and_mantissa(this->exponent, this->mantissa); 
}


std::vector<std::byte> ColourComponentScalingMarkerSegment::get_bytes() const {
  //SCC (2 bytes)
  auto marker_bytes =
      Markers::get_bytes(ColourComponentScalingMarkerSegment::marker_code);
  auto bytes = std::vector<std::byte>(marker_bytes.begin(), marker_bytes.end());
  
  //SLscc (+1 byte)
  BinaryTools::append_big_endian_bytes(bytes, SLscc);

  const auto colour_component_index = this->get_colour_component_index();

  //Lscc (+2 bytes)
  if (std::holds_alternative<uint8_t>(colour_component_index)) {
    BinaryTools::append_big_endian_bytes(bytes, static_cast<uint16_t>(6));
  } else {
    BinaryTools::append_big_endian_bytes(bytes, static_cast<uint16_t>(8));
  }
  //Cscc (+1 or +2 bytes)
  std::visit(
      [&bytes](
          const auto& v) { BinaryTools::append_big_endian_bytes(bytes, v); },
      colour_component_index);

  //Spscc (+2 bytes)
  BinaryTools::append_big_endian_bytes(bytes, this->get_Spscc());

  return bytes;
}
