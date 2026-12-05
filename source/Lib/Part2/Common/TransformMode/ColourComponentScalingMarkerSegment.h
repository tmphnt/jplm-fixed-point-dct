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

/** \file     ColourComponentScalingMarkerSegment.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-03-17
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_COLOURCOMPONENTSCALINGMARKERSEGMENT_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_COLOURCOMPONENTSCALINGMARKERSEGMENT_H__

#include <cmath>
#include <cstdint>
#include <variant>
#include <vector>
#include "Lib/Common/Boxes/Generic/ContiguousCodestreamCode.h"
#include "Lib/Part2/Common/TransformMode/Markers.h"
#include "Lib/Utils/Stream/BinaryTools.h"


class ColourComponentScalingMarkerSegment {
 protected:
  static constexpr auto marker_code = Marker::SCC;
  bool more_than_256_colour_components;
  std::variant<uint8_t, uint16_t> colour_component;
  uint8_t exponent;  // 0...   31
  uint16_t mantissa;  // 0... 2047


  uint8_t get_exponent_from_Spscc(uint16_t Spscc) const {
    uint8_t exp = (Spscc >> 11) & 0x1F;  // 0x1F == 0001 1111
    return exp;
  }


  uint16_t get_mantissa_from_Spscc(uint16_t Spscc) const {
    return (Spscc & 0x7FF);
  }


  //TODO: test this conversion
  uint16_t get_Spscc_from_exponent_and_mantissa(uint8_t exponent, uint16_t mantissa) const {
    //0xF800 == 1111 1000 0000 0000
    uint16_t exponent_part = (exponent << 11) & 0xF800;
    return mantissa+exponent_part;
  }

  uint16_t get_Spscc() const {
    return this->get_Spscc_from_exponent_and_mantissa(this->exponent, this->mantissa);
  }


  uint16_t get_Spscc_from_double(double desired_scaling_factor) const;

  
  double get_scaling_factor_from_exponent_and_mantissa(uint8_t exponent, uint16_t mantissa) const;


 public:
  static constexpr uint8_t SLscc = 0;

  ColourComponentScalingMarkerSegment(bool has_more_than_256_colour_components,
      std::size_t colour_component_index, uint16_t Spscc);


  ColourComponentScalingMarkerSegment(
      std::size_t NC, std::size_t colour_component_index, uint16_t Spscc);

    
  ColourComponentScalingMarkerSegment(
      std::size_t NC, std::size_t colour_component_index, double desired_scaling_factor);


  ~ColourComponentScalingMarkerSegment() = default;


  uint8_t get_exponent() const;


  uint16_t get_mantissa() const;


  std::variant<uint8_t, uint16_t> get_colour_component_index() const;


  bool has_more_than_256_colour_components() const;


  double get_scaling_factor() const;


  std::vector<std::byte> get_bytes() const;
};

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_COLOURCOMPONENTSCALINGMARKERSEGMENT_H__ */