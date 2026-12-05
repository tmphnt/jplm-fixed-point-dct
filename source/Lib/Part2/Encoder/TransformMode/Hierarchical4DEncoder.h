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

/** \file     Hierarchical4DEncoder.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \author   Murilo Bresciani
 *  \date     2019-09-26
 */

#ifndef JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_HIERARCHICAL4DENCODER_H__
#define JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_HIERARCHICAL4DENCODER_H__

#include <assert.h>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdlib.h>
#include <string.h>
#include <tuple>

#include "cppitertools/product.hpp"
#include "cppitertools/zip.hpp"

#include "Lib/Part2/Common/TransformMode/Block4D.h"
#include "Lib/Part2/Common/TransformMode/Hierarchical4DCodec.h"
#include "Lib/Part2/Common/TransformMode/LightFieldConfigurationMarkerSegment.h"

#include "Lib/Part2/Encoder/TransformMode/ABACEncoder.h"
#include "Lib/Part2/Encoder/TransformMode/RDCostResult.h"

#include "Lib/Utils/Stream/BinaryTools.h"

class Hierarchical4DEncoder : public Hierarchical4DCodec {
 private:
  static constexpr block4DElementType ONES_MASK = std::numeric_limits<block4DElementType>::max();
  const std::size_t temporary_buffer_size;
  const std::unique_ptr<double[]> temporary_buffer;
  bool already_found_optimal_bit_plane = false;

  ProbabilityModelsHandler optimization_probability_models;
  

  //here for performance reasons... if put in the get_optimum_bit_plane it slows the code
  //must only be used in get_optimum_bit_plane, as it is not reset after that
  mutable ProbabilityModelsHandler optimum_bit_plane_optimization_model;


  ABACEncoder entropy_coder;


  template<HexadecaTreeFlag hexadecatree_flag>
  void encode_hexadecatree_flag(const uint8_t bitplane){
    auto& probability_model_0 =
        probability_models[(bitplane << 1) + SPLIT_PROB_MODEL_INDEX];
    constexpr bool bit_model_0 = hexadecatree_flag == HexadecaTreeFlag::zeroBlock;
    entropy_coder.encode_bit<bit_model_0>(probability_model_0);
    probability_model_0.update<bit_model_0>();
    if constexpr (!bit_model_0) {//i.e., hexadecatree_flag != HexadecaTreeFlag::zeroBlock
      auto& probability_model_1 = 
        probability_models[(bitplane << 1) + SPLIT_PROB_MODEL_INDEX + 1];
      constexpr bool bit_model_1 = hexadecatree_flag == HexadecaTreeFlag::splitBlock;
      entropy_coder.encode_bit<bit_model_1>(probability_model_1);
      probability_model_1.update<bit_model_1>();
    }
  }


 public:
  std::vector<HexadecaTreeFlag> hexadecatree_flags;


  bool has_optimal_bit_plane() const {
    return already_found_optimal_bit_plane;
  }


  void find_and_set_optimum_bit_plane(const double lambda) {
    this->set_inferior_bit_plane(this->find_optimum_bit_plane(lambda));
    this->already_found_optimal_bit_plane = true;
  }


  Hierarchical4DEncoder(const uint8_t maximum_bitplane, const size_t temporary_buffer_size)
      : Hierarchical4DCodec(maximum_bitplane),
        temporary_buffer_size(temporary_buffer_size),
        temporary_buffer(std::make_unique<double[]>(temporary_buffer_size)),
        optimization_probability_models(probability_models) {
  }


  virtual ~Hierarchical4DEncoder() = default;


  bool get_mSubbandLF_significance(uint32_t threshold,
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& range) const;


  void encode_coefficient(const int coefficient, const uint8_t bitplane);


  template<PartitionFlag partition_flag>
  void encode_partition_flag() {
    const auto& probability_model = probability_models[0];
    if constexpr(partition_flag == PartitionFlag::transform) {
      entropy_coder.encode_bit<0>(probability_model);
    } else {
      entropy_coder.encode_bit<1>(probability_model);
      constexpr auto bit = partition_flag == PartitionFlag::viewSplit;
      entropy_coder.encode_bit<bit>(probability_model);
    }
  }

  
  void encode_inferior_bit_plane_value();
  
  
  void encode_hexadecatree(const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& length,
      const uint8_t bitplane, int& flagIndex);
  
  
  RDCostResult encode_sub_block(const double lambda);


  RDCostResult get_rd_for_below_inferior_bit_plane(
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& lengths);

  
  RDCostResult get_rd_for_unitary_block(
      const LightfieldCoordinate<uint32_t>& position, const double lambda,
      const uint8_t bitplane);

  
  std::pair<RDCostResult, std::vector<HexadecaTreeFlag>> rd_optimize_hexadecatree(
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& lengths, const double lambda,
      const uint8_t bitplane);
  
  
  uint8_t find_optimum_bit_plane(const double lambda) const;
  
  
  void load_optimizer_state();
  
  
  void set_optimization_model(const ProbabilityModelsHandler& model);
  
  
  ProbabilityModelsHandler get_optimization_model() const;


  void show_inferior_bit_plane() const;


  void write_sob_marker() {
    auto& codestream_code = entropy_coder.get_ref_to_codestream_code();
    codestream_code.push_bytes(Markers::get_bytes(Marker::SOB));
  }


  std::unique_ptr<ContiguousCodestreamCode>&& move_codestream_code_out();
};

#endif /* end of include guard: JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_HIERARCHICAL4DENCODER_H__ */