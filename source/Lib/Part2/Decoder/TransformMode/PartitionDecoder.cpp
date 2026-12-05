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

/** \file     PartitionDecoder.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Murilo Bresciani
 *  \date     2025-05-04
 */

#include "PartitionDecoder.h"


Block4D PartitionDecoder::decode_partition(uint16_t channel,
    Hierarchical4DDecoder &hierarchical_decoder,
    const LightfieldDimension<uint32_t> &size) {

  mPartitionData = std::make_unique<Block4D>(size);
  hierarchical_decoder.block = std::make_unique<Block4D>(size);

  hierarchical_decoder.set_inferior_bit_plane(hierarchical_decoder.decode_integer(MINIMUM_BITPLANE_PRECISION));

  auto partitioner = Partitioner<int, uint32_t>({0,0,0,0}, size, {1,1,1,1});
  decode_partition(channel, partitioner, hierarchical_decoder);

  return Block4D(std::move(*mPartitionData));
}


void PartitionDecoder::decode_partition(uint16_t channel, const Partitioner<int, uint32_t>& partitioner, Hierarchical4DDecoder &hierarchical_decoder) {
  switch (hierarchical_decoder.decode_partition_flag()) {
    case PartitionFlag::transform: {
      return decode_transform_partition(channel, partitioner, hierarchical_decoder);
    }
    case PartitionFlag::spatialSplit: {
      return decode_partition<PartitionFlag::spatialSplit>(channel, partitioner, hierarchical_decoder);
    }
    case PartitionFlag::viewSplit: {
      return decode_partition<PartitionFlag::viewSplit>(channel, partitioner, hierarchical_decoder);
    }
  }
}


void PartitionDecoder::decode_transform_partition(uint16_t channel,
    const Partitioner<int, uint32_t>& partitioner,
    Hierarchical4DDecoder &hierarchical_decoder) {

  const auto& length = partitioner.get_lenghts();
  const auto& position = partitioner.get_position();
  hierarchical_decoder.block->set_length(length);
  hierarchical_decoder.block->fill_with_zeros();
  hierarchical_decoder.decode_block({0, 0, 0, 0}, length, hierarchical_decoder.get_superior_bit_plane());


  // In Part 2 the scaling is performed before the 4D inverse transform, as:
  // inverse_scale_block(
  //     hierarchical_decoder.block, scaling_factors[channel]);
  // In this method,  hierarchical_decoder.block is divided by the 
  // scaling_factor_for_colour_component, i.e., 
  // hierarchical_decoder.block/=scaling_factor_for_colour_component
  // This is not required in this implementation, as the scaling factor is
  // used in the DCT4DBlock inverse method 

  DCT4DBlock dctblock(std::move(*hierarchical_decoder.block.release()));  //uses move in the initialization of transformed block.
  hierarchical_decoder.block = std::make_unique<Block4D>(std::move(dctblock.inverse(scaling_factors[channel])));

  mPartitionData->copy_sub_block_from(*hierarchical_decoder.block, {0, 0, 0, 0}, position);
}


void PartitionDecoder::set_colour_component_scaling_factor(
    const std::size_t colour_component_index, double scaling_factor) {
  this->scaling_factors[colour_component_index] = scaling_factor;
}


void PartitionDecoder::set_number_of_colour_components(
    uint16_t number_of_colour_components) {
  this->scaling_factors = std::vector<double>(number_of_colour_components, 1.0);
}
