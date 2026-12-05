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

/** \file     Hierarchical4DDecoder.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Murilo Bresciani
 *  \date     2019-09-26
 */

#include "Hierarchical4DDecoder.h"


void Hierarchical4DDecoder::start() {
  entropy_decoder.start();  //initializes entropy decoder
}


void Hierarchical4DDecoder::set_superior_bit_plane(uint8_t value) {
  superior_bit_plane = value;
}


void Hierarchical4DDecoder::decode_block(const LightfieldCoordinate<uint32_t>& position, const LightfieldDimension<uint32_t>& length, int bitplane) {
  if (bitplane < inferior_bit_plane || inferior_bit_plane == 0) {
    return;
  }

  if (length.get_number_of_pixels_per_lightfield() == 1) {  //perhaps & instead of *?
    const auto coefficient = decode_coefficient(bitplane);
    block->set_sample_at(coefficient, position);
    return;
  }

  switch (decode_segmentation_flag(bitplane)) {
    case HexadecaTreeFlag::lowerBitPlane:
      decode_block(position, length, bitplane - 1);
      break;
    case HexadecaTreeFlag::splitBlock: {
      for_each_hexadecatree_child(length, position,
        [&](const LightfieldCoordinate<uint32_t>& new_pos, const LightfieldDimension<uint32_t, false>& new_len) {
            decode_block(new_pos, new_len, bitplane);
        }
      );
      break;
    }
    case HexadecaTreeFlag::zeroBlock: {
      const auto& [length_t, length_s, length_v, length_u] = length;
      const auto& [position_t, position_s, position_v, position_u] = position;
      for (uint32_t t = 0; t < length_t; ++t) {
        for (uint32_t s = 0; s < length_s; ++s) {
          for (uint32_t v = 0; v < length_v; ++v) {
            for (uint32_t u = 0; u < length_u; ++u) {
              // TODO: optimize for speed...
              block->set_sample_at(0, {position_t + t, position_s + s, position_v + v, position_u + u});
            }
          }
        }
      }
      break;
    }
    default:
      std::cerr << "Invalid segmentation flag." << std::endl;
      exit(3);
  }
}


int Hierarchical4DDecoder::decode_coefficient(int bitplane) {
  int magnitude = 0;
  int bit_position = bitplane;

  for (bit_position = bitplane; bit_position >= inferior_bit_plane;
       --bit_position) {
    magnitude <<= 1;
    auto bit = entropy_decoder.decode_bit(
        probability_models[bit_position + SYMBOL_PROBABILITY_MODEL_INDEX]);
    if (bit_position > BITPLANE_BYPASS) {
      probability_models[bit_position + SYMBOL_PROBABILITY_MODEL_INDEX].update(
          bit);
    }
    if (bit) {
      ++magnitude;
    }
  }
  magnitude = magnitude << inferior_bit_plane;
  if (magnitude > 0) {
    magnitude += (1 << inferior_bit_plane) / 2;
    if (entropy_decoder.decode_bit(probability_models[0])) {
      magnitude = -magnitude;
    }
  }
  return magnitude;
}


HexadecaTreeFlag Hierarchical4DDecoder::decode_segmentation_flag(int bitplane) {
  auto msb = entropy_decoder.decode_bit(
      probability_models[(bitplane << 1) + SPLIT_PROB_MODEL_INDEX]);
  if (bitplane > BITPLANE_BYPASS_FLAGS)
    probability_models[(bitplane << 1) + SPLIT_PROB_MODEL_INDEX].update(
        msb);
  if (!msb) {
    auto lsb = entropy_decoder.decode_bit(
        probability_models[(bitplane << 1) + 1 +
                           SPLIT_PROB_MODEL_INDEX]);
    if (bitplane > BITPLANE_BYPASS_FLAGS)
      probability_models[(bitplane << 1) + 1 + SPLIT_PROB_MODEL_INDEX]
          .update(lsb);
    if (lsb) {  //01 = 1 = splitBlock
      return HexadecaTreeFlag::splitBlock;
    }  //00
    return HexadecaTreeFlag::lowerBitPlane;
  }  //10
  return HexadecaTreeFlag::zeroBlock;
}


PartitionFlag Hierarchical4DDecoder::decode_partition_flag(void) {
  if (!entropy_decoder.decode_bit(probability_models[0]))  //=0
    return PartitionFlag::transform;
  //1
  if (entropy_decoder.decode_bit(probability_models[0]))  //1
    return PartitionFlag::viewSplit;  //11
  return PartitionFlag::spatialSplit;  //10
}


int Hierarchical4DDecoder::decode_integer(int precision) {
  int integerValue = 0;
  for (int n = 0; n < precision; ++n) {
    auto bit = entropy_decoder.decode_bit(probability_models[0]);
    integerValue = (integerValue << 1) + bit;
  }
  return integerValue;
}
