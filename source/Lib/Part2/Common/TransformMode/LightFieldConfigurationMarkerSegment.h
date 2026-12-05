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

/** \file     LightFieldConfigurationMarkerSegment.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2019-10-15
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDCONFIGURATIONMARKERSEGMENT_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDCONFIGURATIONMARKERSEGMENT_H__

#include <cmath>
#include <cstdint>
#include <vector>
#include "Lib/Common/Boxes/Generic/ContiguousCodestreamCode.h"
#include "Lib/Part2/Common/LightfieldDimension.h"
#include "Lib/Part2/Common/TransformMode/CommonExceptions.h"
#include "Lib/Part2/Common/TransformMode/ComponentSsizParameter.h"
#include "Lib/Part2/Common/TransformMode/Markers.h"
#include "Lib/Utils/Stream/BinaryTools.h"


class LightFieldConfigurationMarkerSegment {
 private:
   double sum_logs_of_block_size() const {
    // log2 (BLOCK-SIZE_t)+log2(BLOCK-SIZE_s) +log2 (BLOCK-SIZE_v)+log2(BLOCK-SIZE_u)
    const auto& [t,s,v,u] = block_dimension;
    return log2(t)+log2(s)+log2(v)+log2(u);
  }


  void set_max_bitplanes_maximum_values() {
    //compute max_bitplane?
    //  Number less than or equal to (Ssizi AND 0x7F)+log2 (BLOCK-SIZE_t)+log2(BLOCK-SIZE_s) +log2 (BLOCK-SIZE_v)+log2(BLOCK-SIZE_u)
    // Ssizi & 127
    //
    const auto common = static_cast<uint8_t>(ceil(sum_logs_of_block_size()));
    for (uint16_t i = 0; i < get_number_of_colour_components(); ++i) {
      //!\todo check for overflow
      auto computed = (Ssiz_vector[i]() & static_cast<uint8_t>(0x7F))+common; //T.B18
      if (max_bitplane[i] > computed) {
        max_bitplane[i] = computed;
      }
    }
  }


 protected:
  static constexpr auto marker_code = Marker::LFC;
  static constexpr uint8_t SLlfc = 0;
  // uint16_t Llfc; //42 to 32808
  LightfieldDimension<uint32_t>
      lightfield_dimension;  //ROWS, COLUMNS, HEIGHT, WIDTH
  // uint16_t NC; //!< NC, number of (colour) components
  std::vector<ComponentSsizParameter>
      Ssiz_vector;  //!< Ssiz^i (NC is the size of Ssiz_vector)
  // uint32_t number_of_4d_blocks; //!< N_4D;
  LightfieldDimension<uint32_t> block_dimension;  //!< BLOCK-SIZE_ (t, s, v, u)
  std::vector<uint8_t> max_bitplane;
  uint8_t border_blocks_policy;  //!< TRNC


 public:
  LightFieldConfigurationMarkerSegment(
      const LightfieldDimension<uint32_t>& lightfield_dimension,
      const std::vector<ComponentSsizParameter>& Ssiz,
      const LightfieldDimension<uint32_t>& block_dimension,
      const std::vector<uint8_t>& max_bitplane, uint8_t border_blocks_policy, bool compute_max_bitplane = false)
      : lightfield_dimension(lightfield_dimension), Ssiz_vector(Ssiz),
        block_dimension(block_dimension), max_bitplane(max_bitplane),
        border_blocks_policy(border_blocks_policy) {
    if (compute_max_bitplane) {
      set_max_bitplanes_maximum_values();
    }
  }


  //! \todo Create a move constructor for LightFieldConfigurationMarkerSegment


  virtual ~LightFieldConfigurationMarkerSegment() = default;


  uint16_t get_number_of_colour_components() const noexcept;


  uint16_t get_length_of_marker_segment() const noexcept;


  uint32_t get_number_of_4d_blocks() const;


  const LightfieldDimension<uint32_t>& get_ref_to_block_dimension() const;


  const LightfieldDimension<uint32_t>& get_ref_to_lightfield_dimension() const;


  const std::vector<uint8_t>& get_ref_to_max_bitplanes() const;


  uint8_t get_max_bitplane_at_channel(const std::size_t channel) const;


  const std::vector<ComponentSsizParameter>& get_ref_to_bitdepths();


  uint8_t get_max_bitdepth_at_channel(const std::size_t channel);


  uint8_t get_border_blocks_policy() const;


  std::vector<std::byte> get_bytes() const;


  //!\todo move to cpp
  std::string toString() const {
    std::ostringstream oss;
    oss << "| LFC | ";
    oss << "SLlfc: " << static_cast<uint32_t>(SLlfc) << " | ";
    oss << "LLfc: " << get_length_of_marker_segment() << " | ";
    oss << "ROWS: " << lightfield_dimension.get_t() << " | ";
    oss << "COLUMNS: " << lightfield_dimension.get_s() << " | ";
    oss << "HEIGHT: " << lightfield_dimension.get_v() << " | ";
    oss << "WIDTH: " << lightfield_dimension.get_u() << " | ";
    oss << "NC: " << get_number_of_colour_components() << " | ";
    int i = 0;
    for (const auto& Ssiz : Ssiz_vector) {
        oss << "Ssiz("<< i++ << "): " << static_cast<int>(Ssiz()) << " | ";
    }
    oss << "N_4D: " << get_number_of_4d_blocks() << " | ";
    i=0;
    for (const auto& max_bp : max_bitplane) {
        oss << "max_bitplane("<< i++ << "): " << static_cast<int>(max_bp) << " | ";
    }
    oss << "BLOCK-SIZE_t: " << block_dimension.get_t() << " | ";
    oss << "BLOCK-SIZE_s: " << block_dimension.get_s() << " | ";
    oss << "BLOCK-SIZE_v: " << block_dimension.get_v() << " | ";
    oss << "BLOCK-SIZE_u: " << block_dimension.get_u() << " | ";
    oss << "BORDER_BLOCKS_POLICY: " << border_blocks_policy << " |" << std::endl;
    return oss.str();
  }
};


#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDCONFIGURATIONMARKERSEGMENT_H__ */