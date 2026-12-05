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

/** \file     DCT4DBlock.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2019-03-21
 */

#include "DCT4DBlock.h"
#include <array>
#include <stdexcept>
#include "FixedPointDCT4D.h"


DCT4DBlock::DCT4DBlock(const Block4D& block, double scaling_factor, int fixed_point_fractional_bits)
    : Transformed4DBlock(block) {
  DCT4DCoefficientsManager& manager(
      DCT4DCoefficientsManager::get_instance(true));
  
  const auto& [length_t, length_s, length_v, length_u] = length;
  auto coefficients =
      std::make_tuple(manager.get_coefficients_for_size(length_t),  //
          manager.get_coefficients_for_size(length_s),
          manager.get_coefficients_for_size(length_v),
          manager.get_coefficients_for_size(length_u));

  auto weights =
      std::make_tuple(manager.get_weight_for_size_in_dimension(
                          length_t, LightFieldDimensions::T),  //
          manager.get_weight_for_size_in_dimension(
              length_s, LightFieldDimensions::S),
          manager.get_weight_for_size_in_dimension(
              length_v, LightFieldDimensions::V),
          manager.get_weight_for_size_in_dimension(
              length_u, LightFieldDimensions::U));

  auto n = length.get_number_of_pixels_per_lightfield();

  double gain = std::get<0>(weights) * std::get<0>(weights) *
                std::get<1>(weights) * std::get<1>(weights) *
                std::get<2>(weights) * std::get<2>(weights) *
                std::get<3>(weights) * std::get<3>(weights);

  this->mult = gain * static_cast<double>(n);

  // fixed-point DCT (only in the encoder, when the option fixed_point_fractional_bits is bigger than 0)
  if (fixed_point_fractional_bits > 0) {
    // the fixed-point DCT does not use the scaling factor of the colour component,
    // so it only works when it is 1 (the default, which is what the CTC uses)
    if (scaling_factor != 1.0) {
      throw std::runtime_error("Fixed-point DCT: needs scaling factor 1 for the colour component");
    }
    std::array<std::size_t, 4> block_lengths = {length.get_t(), length.get_s(), length.get_v(), length.get_u()};
    std::array<double, 4> block_weights = {
        std::get<0>(weights), std::get<1>(weights), std::get<2>(weights), std::get<3>(weights)};
    this->mPixelData =
        FixedPointDCT4D::forward(block.mPixelData, block_lengths, block_weights, fixed_point_fractional_bits);
    return;
  }

  do_4d_transform(block.mPixelData, 1.0/scaling_factor, true, coefficients, weights);
}


Block4D DCT4DBlock::inverse(double scaling_factor) {
  DCT4DCoefficientsManager& manager(
      DCT4DCoefficientsManager::get_instance(false));

  auto coefficients =
      std::make_tuple(manager.get_coefficients_for_size(length.get_t()),  //
          manager.get_coefficients_for_size(length.get_s()),
          manager.get_coefficients_for_size(length.get_v()),
          manager.get_coefficients_for_size(length.get_u()));

  auto weights =
      std::make_tuple(1.0 / manager.get_weight_for_size_in_dimension(
                                length.get_t(), LightFieldDimensions::T),  //
          1.0 / manager.get_weight_for_size_in_dimension(
                    length.get_s(), LightFieldDimensions::S),
          1.0 / manager.get_weight_for_size_in_dimension(
                    length.get_v(), LightFieldDimensions::V),
          1.0 / manager.get_weight_for_size_in_dimension(
                    length.get_u(), LightFieldDimensions::U));

  return Transformed4DBlock::inverse(scaling_factor, coefficients, weights);
}
