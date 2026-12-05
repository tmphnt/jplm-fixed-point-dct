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

/** \file     Hierarchical4DEncoder.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Murilo Bresciani
 *  \date     2019-09-26
 */

#include "Hierarchical4DEncoder.h"
#include "cppitertools/product.hpp"

//!\todo: split this class in at least 3: Hierarchical4DOptimizer, Hierarchical4DEncoder, Hierarchical4DHandler (base)


void Hierarchical4DEncoder::show_inferior_bit_plane() const {
  std::cerr << "Inferior bit plane value: "
            << static_cast<uint32_t>(this->get_inferior_bit_plane()) << "\n";
}


std::unique_ptr<ContiguousCodestreamCode>&&
Hierarchical4DEncoder::move_codestream_code_out() {
  return entropy_coder.move_codestream_code_out();
}


RDCostResult Hierarchical4DEncoder::encode_sub_block(const double lambda) {
  // hexadecatree_flags.clear();

  const auto& lengths = block->get_dimension();
  const auto& initial_position = LightfieldCoordinate<uint32_t>(0,0,0,0);

  // auto lengths = block.get_dimension().as_tuple();
  const auto& [rd_cost, flags] = rd_optimize_hexadecatree(initial_position, lengths, lambda, superior_bit_plane);
  hexadecatree_flags = std::move(flags);

  int hexadecatree_flag_index = 0;
  encode_hexadecatree(initial_position, lengths, superior_bit_plane,
      hexadecatree_flag_index);
  return rd_cost;
}


bool Hierarchical4DEncoder::get_mSubbandLF_significance(const uint32_t threshold,
    const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& range) const {

    const auto [t_begin, s_begin, v_begin, u_begin] = position;
    const auto [t_end, s_end, v_end, u_end] = range;

    for (auto t = t_begin; t < t_end; ++t) {
        for (auto s = s_begin; s < s_end; ++s) {
            for (auto v = v_begin; v < v_end; ++v) {
                // Get the starting position for this line in the u-dimension
                auto start_index = block->get_linear_position({t, s, v, u_begin});
                // Get the ending position
                auto end_index = start_index + (u_end - u_begin);
                
                // Iterate through the relevant slice of mPixelData
                for (auto i = start_index; i < end_index; ++i) {
                    if (std::abs(static_cast<int64_t>(block->mPixelData[i])) >= static_cast<int64_t>(threshold)) {
                        return true; // Found a significant coefficient
                    }
                }
            }
        }
    }

    return false; // No significant coefficients found
}


inline bool get_bit(const int magnitude, const int bit_position) {
  return (magnitude >> bit_position) & 0x1;
}


RDCostResult Hierarchical4DEncoder::get_rd_for_below_inferior_bit_plane(
    const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& length) {
  double signal_energy = 0.0;
  auto temp = temporary_buffer.get();
  
  assert(static_cast<std::size_t>(length.get_u()) <= temporary_buffer_size);
  
  for (const auto& [t,s,v] : length.get_3d_iterator()) {
        auto initial_ptr =
            block->mPixelData.data() +
            block->get_linear_position({position.get_t() + t,
                position.get_s() + s, position.get_v() + v, position.get_u()});
        auto final_ptr = initial_ptr + length.get_u();
        std::transform(initial_ptr, final_ptr, temp, [](int value) -> double {
          return static_cast<double>(value) * static_cast<double>(value);
        });
        signal_energy = std::accumulate(temp, temp + length.get_u(), signal_energy);
  }
  //signal energy seems to be the error. As there is no rate (=0), lambda is not important and j is equal error
  return RDCostResult(signal_energy, signal_energy, 0.0, signal_energy);
}


RDCostResult Hierarchical4DEncoder::get_rd_for_unitary_block(
    const LightfieldCoordinate<uint32_t>& position, const double lambda,
    const uint8_t bitplane) {
  const int magnitude = std::abs(block->get_pixel_at(position));
  double accumulated_rate = 0.0;


  for (auto bit_position = bitplane; bit_position >= inferior_bit_plane; --bit_position) {
    const auto bit = get_bit(magnitude, bit_position);
    accumulated_rate += optimization_probability_models.get_rate_of_model_and_update(bit, bit_position, SYMBOL_PROBABILITY_MODEL_INDEX);
  }

  int bit_mask = ONES_MASK << inferior_bit_plane;
  int quantized_magnitude = magnitude & bit_mask;
  if (quantized_magnitude != 0) {
    accumulated_rate += 1.0;
    quantized_magnitude += (1 << (inferior_bit_plane - 1));
  }
  double distortion = magnitude - quantized_magnitude;
  distortion *= distortion;  //distortion squared

  return RDCostResult(distortion + lambda * accumulated_rate, distortion,
      accumulated_rate, static_cast<double>(magnitude) * magnitude);
}


std::pair<RDCostResult, std::vector<HexadecaTreeFlag>> Hierarchical4DEncoder::rd_optimize_hexadecatree(
    const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& length, const double lambda,
    const uint8_t bitplane) {

  if (bitplane < inferior_bit_plane || inferior_bit_plane == 0) {
    return {get_rd_for_below_inferior_bit_plane(position, length), std::vector<HexadecaTreeFlag>()};
  }
  if (length.has_unitary_area()) {
    return {get_rd_for_unitary_block(position, lambda, bitplane), std::vector<HexadecaTreeFlag>()};
  }

  const auto initial_probability_model = optimization_probability_models;

  const auto min_range = position + length;

  const auto should_split_block = get_mSubbandLF_significance(1 << bitplane, position, min_range);

  const auto split_flags_rate = optimization_probability_models.get_split_rate(bitplane, should_split_block);

  auto rd_cost_of_split = RDCostResult(lambda * split_flags_rate, 0.0, split_flags_rate, 0.0);

  std::vector<HexadecaTreeFlag> hexadecatree_flags_local;

  //evaluate the cost J0 to encode this subblock
  if (should_split_block) {
    //there was at least one value larger than the threshold (1<<bitplane), it will break the planes by half
    std::vector<HexadecaTreeFlag> hexadecatree_flags_split;

    for_each_hexadecatree_child(length, position,
      [&](const auto& new_pos, const auto& new_len) {
          const auto& returned_pair = rd_optimize_hexadecatree(new_pos, new_len, lambda, bitplane);
          rd_cost_of_split += std::get<0>(returned_pair);
          const auto& flags = std::get<1>(returned_pair);
          hexadecatree_flags_local.reserve(hexadecatree_flags_local.size() + flags.size());
          hexadecatree_flags_local.insert(hexadecatree_flags_local.end(), flags.begin(), flags.end());
      }
    );

  } else {  
    //this means that there is no value larger than the threshold (1<<bitplane). this lower the bitplane (i.e., bitplane - 1)
    const auto& [rd_cost, flags] = rd_optimize_hexadecatree(position, length, lambda, bitplane - 1);
    rd_cost_of_split+=rd_cost;

    hexadecatree_flags_local.reserve(hexadecatree_flags_local.size() + flags.size());
    hexadecatree_flags_local.insert(hexadecatree_flags_local.end(), flags.begin(), flags.end());
  }

  const auto& split_energy = rd_cost_of_split.get_energy();
  const auto model_index = (bitplane << 1) + SPLIT_PROB_MODEL_INDEX;
  auto rate_of_zero = initial_probability_model[model_index].get_rate<1>();
  auto rd_cost_of_zero = RDCostResult(split_energy+lambda * rate_of_zero, split_energy, rate_of_zero, split_energy);
  

  //Choose the lowest cost
  if ((rd_cost_of_split < rd_cost_of_zero) || ((bitplane == inferior_bit_plane) && (!should_split_block))) {
    std::vector<HexadecaTreeFlag> hexadecatree_flags;
    hexadecatree_flags.reserve(hexadecatree_flags_local.size()+1);
    //when entering here it the choice is between split and lower. If should_split_block is true, then split. Otherwise, lower.
    hexadecatree_flags.emplace_back(should_split_block ? HexadecaTreeFlag::splitBlock : HexadecaTreeFlag::lowerBitPlane);    
    hexadecatree_flags.insert(hexadecatree_flags.end(), hexadecatree_flags_local.begin(), hexadecatree_flags_local.end());
    return std::make_pair(rd_cost_of_split, hexadecatree_flags);
  }
  //else
  optimization_probability_models = initial_probability_model;
  optimization_probability_models[(bitplane << 1) + SPLIT_PROB_MODEL_INDEX].update<1>();

  return std::make_pair(rd_cost_of_zero, std::vector<HexadecaTreeFlag>({HexadecaTreeFlag::zeroBlock}));
}


void Hierarchical4DEncoder::encode_hexadecatree(
    const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& length,
    const uint8_t bitplane, int& hexadecatree_flag_index) {
  if (bitplane < inferior_bit_plane || inferior_bit_plane == 0) {
    return; //base case, ends the recursive calls
  }
  if (length.has_unitary_area()) {
    //once the hexadecatree has a single coefficient as child node, encodes that coefficient
    encode_coefficient(block->get_pixel_at(position), bitplane);
    return;
  }
  switch (hexadecatree_flags[hexadecatree_flag_index++]) {
    case HexadecaTreeFlag::lowerBitPlane: {
      encode_hexadecatree_flag<HexadecaTreeFlag::lowerBitPlane>(bitplane);
      encode_hexadecatree(position, length, bitplane - 1, hexadecatree_flag_index);
      return;
    }
    case HexadecaTreeFlag::zeroBlock: {
      encode_hexadecatree_flag<HexadecaTreeFlag::zeroBlock>(bitplane);
      return;
    }
    case HexadecaTreeFlag::splitBlock: {
      encode_hexadecatree_flag<HexadecaTreeFlag::splitBlock>(bitplane);

      for_each_hexadecatree_child(length, position, 
        [&](const auto& new_pos, const auto& new_len) {
          encode_hexadecatree(new_pos, new_len, bitplane, hexadecatree_flag_index);
        }
      );

      return;
    }
  }
}


void Hierarchical4DEncoder::encode_coefficient(const int coefficient, const uint8_t bitplane) {
  auto there_is_one = false; 
  const int magnitude = std::abs(coefficient);
  for (auto bit_position = bitplane; bit_position >= inferior_bit_plane;
       --bit_position) {
    const auto bit = get_bit(magnitude, bit_position);
    const auto context = bit_position + SYMBOL_PROBABILITY_MODEL_INDEX;
    entropy_coder.encode_bit(bit, probability_models[context]);
    probability_models[context].update(bit);
    there_is_one |= bit;
  }
  if (there_is_one) {
    //means that at least one of the encoded bits is 1, i.e., the encoded coefficient is != 0, so it can have a sign
    entropy_coder.encode_bit(coefficient < 0, probability_models[0]);
    //encodes sign, as sign = (coefficient < 0) ? 1 : 0
  }
}


void Hierarchical4DEncoder::encode_inferior_bit_plane_value() {
  const auto& probability_model = probability_models[0];
  for (auto bit_position = MINIMUM_BITPLANE_PRECISION - 1; bit_position >= 0; --bit_position) {
    int bit = get_bit(inferior_bit_plane, bit_position);
    entropy_coder.encode_bit(bit, probability_model);
  }
}


//searches for the optimum bitplane considering RD
uint8_t Hierarchical4DEncoder::find_optimum_bit_plane(const double lambda) const {
  const auto subbandSize = block->get_number_of_elements();
  const auto ptr_limit = block->mPixelData.data() + subbandSize;
  auto j_min = std::numeric_limits<double>::max();
  auto optimum_bit_plane = uint8_t{0};  //Irrelevant initial value

  auto accumulatedRate = 0.0;

  for (int bit_position = superior_bit_plane; bit_position >= 0; --bit_position) {
    double distortion = 0.0; //distortion from removing the LSBs
    int sign_rate = 0; //rate required to encode the sign (+-) from a value

    const auto bit_mask = ONES_MASK << bit_position;
    const auto threshold = 1 << bit_position;
    const auto half_threshold = threshold >> 1;

    //using ptr arithmetic to speedup the code
    for (auto data_ptr = block->mPixelData.data(); data_ptr < ptr_limit; ++data_ptr) {
      const auto data = *data_ptr;
      const int magnitude = std::abs(data);
      int quantized_magnitude = magnitude & bit_mask;
      if (quantized_magnitude != 0) {//originally > 0
        ++sign_rate;
        //! \todo check why this sum is used here, but the magnitude is coded without such a sum.
        quantized_magnitude += half_threshold;
      }
      double error = magnitude - quantized_magnitude;
      distortion += error * error;
      if (magnitude >= threshold) {
        const auto bit = get_bit(magnitude, bit_position);
        //increases rate with the rate of encoding the current bit, from msb to lsb
        accumulatedRate += optimum_bit_plane_optimization_model.get_rate_of_model_and_update(bit, bit_position, SYMBOL_PROBABILITY_MODEL_INDEX);
      }
    }

    auto total_rate = accumulatedRate + static_cast<double>(sign_rate);

    //since accumulateRate is monotonically increasing, if lambda*accumulatedRate is > j_min, no other case will be smaller...
    if ((lambda * total_rate) > j_min) { 
      //this early elimination method helps a lot with execution time
      //cannot use J cost for this, as distortion change every execution
      //However, signal_rate rate can be considered for elimination as once the signal is considered for a given bitplane,
      //the remaining bitplanes will also consider that signal, so it is also monotonically increasing
      return optimum_bit_plane;
    }

    //at each iteration there is a chance of reducing the distortion, but with a cost in rate
    auto current_j = distortion + lambda * total_rate;

    if (current_j <= j_min) {
      j_min = current_j;
      optimum_bit_plane = bit_position;
    }
  }

  return optimum_bit_plane;
  //after this operation, the optimizer prob state is reset
}


void Hierarchical4DEncoder::set_optimization_model(
    const ProbabilityModelsHandler& model) {
  optimization_probability_models = model;
}


ProbabilityModelsHandler Hierarchical4DEncoder::get_optimization_model() const {
  return optimization_probability_models;
}


void Hierarchical4DEncoder::load_optimizer_state() {
  optimization_probability_models = probability_models;
}
