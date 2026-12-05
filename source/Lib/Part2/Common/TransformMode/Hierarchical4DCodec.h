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

/** \file     Hierarchical4DCodec.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-02-28
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_HIERARCHICAL4DCODEC_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_HIERARCHICAL4DCODEC_H__


#include <memory>
#include <vector>


#include "Lib/Part2/Common/TransformMode/ABACCodec.h"
#include "Lib/Part2/Common/TransformMode/Block4D.h"
#include "Lib/Part2/Common/TransformMode/HexadecaTreeFlag.h"
#include "Lib/Part2/Common/TransformMode/PartitionFlag.h"
#include "Lib/Part2/Common/TransformMode/ProbabilityModelsHandler.h"


class Hierarchical4DCodec {
 protected:
  static constexpr auto MINIMUM_BITPLANE_PRECISION = 5;
  
  
  static constexpr auto BITPLANE_BYPASS = -1;
  
  
  static constexpr auto BITPLANE_BYPASS_FLAGS = -1;
  
  
  static constexpr auto SYMBOL_PROBABILITY_MODEL_INDEX = 1;
  
  
  static constexpr auto SPLIT_PROB_MODEL_INDEX = ProbabilityModelsHandler::SPLIT_PROB_MODEL_INDEX;
  
  
  ProbabilityModelsHandler probability_models;
  
  
  uint8_t superior_bit_plane;


  uint8_t inferior_bit_plane;


  template<typename T>
  T calculate_new_position(const T first_half, const T position, const T half) {
    return first_half == 0 ? position : position + half;
  }


  template<typename T>
  T calculate_new_lenght(const T first_half, const T length, const T half) {
    return first_half == 0 ? half : length-half;
  }


  template <typename Callable>
  void for_each_hexadecatree_child(const LightfieldDimension<uint32_t>& length,
                                  const LightfieldCoordinate<uint32_t>& position,
                                  Callable&& func)  {
    const auto& [half_t, half_s, half_v, half_u] = length.divided_by_half_in_all_possible_dimensions();
    const auto& [div_t, div_s, div_v, div_u] = length.get_number_of_possible_divisions_by_half();

    _Pragma("GCC unroll 2")
    for (auto t = uint32_t{0}; t < div_t; ++t) {
        const auto new_pos_t = calculate_new_position(t, position.get_t(), half_t);
        const auto new_len_t = calculate_new_lenght(t, length.get_t(), half_t);
        _Pragma("GCC unroll 2")
        for (auto s = uint32_t{0}; s < div_s; ++s) {
            const auto new_pos_s = calculate_new_position(s, position.get_s(), half_s);
            const auto new_len_s = calculate_new_lenght(s, length.get_s(), half_s);
            _Pragma("GCC unroll 2")
            for (auto v = uint32_t{0}; v < div_v; ++v) {
                const auto new_pos_v = calculate_new_position(v, position.get_v(), half_v);
                const auto new_len_v = calculate_new_lenght(v, length.get_v(), half_v);
                _Pragma("GCC unroll 2")
                for (auto u = uint32_t{0}; u < div_u; ++u) {
                    const auto new_pos_u = calculate_new_position(u, position.get_u(), half_u);
                    const auto new_len_u = calculate_new_lenght(u, length.get_u(), half_u);
                    
                    const LightfieldCoordinate<uint32_t> new_pos(new_pos_t, new_pos_s, new_pos_v, new_pos_u);
                    const LightfieldDimension<uint32_t, false> new_len(new_len_t, new_len_s, new_len_v, new_len_u);
                    
                    // Execute the provided lambda/function
                    func(new_pos, new_len);
                }
            }
        }
    }
  }


 public:
  std::unique_ptr<Block4D> block;


  void set_inferior_bit_plane(uint8_t value);


  uint8_t get_inferior_bit_plane() const;


  uint8_t get_superior_bit_plane() const;

  //!\todo check if we can change the name superior_bit_plane for maximum_bit_plane
  Hierarchical4DCodec(const uint8_t superior_bit_plane) : 
    superior_bit_plane(superior_bit_plane), inferior_bit_plane(0) {
  };


  virtual ~Hierarchical4DCodec() = default;


  virtual void reset_probability_models();
};

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_HIERARCHICAL4DCODEC_H__ */