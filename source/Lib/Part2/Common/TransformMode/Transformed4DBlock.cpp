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

/** \file     Transformed4DBlock.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2019-03-19
 */

#include "Transformed4DBlock.h"
#include "Lib/Part2/Common/TransformMode/Padding.h"


bool Transformed4DBlock::operator==(const Block4D& block) const {
  if (block.get_dimension() != length) {
    return false;
  }
  return block.mPixelData == mPixelData;
}


std::size_t Transformed4DBlock::get_energy() const {
  return std::transform_reduce(mPixelData.cbegin(), mPixelData.cend(), 
                static_cast<std::size_t>(0), std::plus{},
                [](auto val) { return std::abs(val); });
}


void Transformed4DBlock::copy_values_to_temp(const double* ptr, std::size_t ptr_forward_stride,
      std::size_t num_elements) const { // marked as const as temp_double is mutable
        
  if (temp_double.size() > num_elements) {
    temp_double.resize(num_elements);
  }

  if (ptr_forward_stride == 1) {
    //can't use memcpy because temp is double and ptr is block4DElementType
    std::copy(ptr, ptr + num_elements, temp_double.data());
  } else {
    for (double* i = temp_double.data(); i < temp_double.data() + num_elements; ++i) {
      *i = *ptr;
      ptr += ptr_forward_stride;
    }
  }
}


void Transformed4DBlock::alloc_temp() {
  auto max = std::max({length.get_t(), length.get_s(), length.get_v(), length.get_u()});
  temp_double = std::vector<double>(max);
}


//this constructor should only be visible to derived classes
Transformed4DBlock::Transformed4DBlock(const Block4D& block) :
  Block4D(block.length, block.mPixelData) { //TODO: check if mPixelData is required...
  alloc_temp();
}


Transformed4DBlock::Transformed4DBlock(const Block4D& block, double scaling_factor, 
    const std::tuple<const double*, const double*, const double*, const double*>
        coefficients,
    const std::tuple<double, double, double, double> transform_gains =
        std::make_tuple(1.0, 1.0, 1.0, 1.0))
    : Transformed4DBlock(block) {
  do_4d_transform(block.mPixelData, 1.0/scaling_factor, true, coefficients, transform_gains);
}


Transformed4DBlock::Transformed4DBlock(Block4D&& source) : Block4D(std::move(source)) {
  alloc_temp();
}


Transformed4DBlock::Transformed4DBlock(Transformed4DBlock&& other) : Block4D(std::move(other)) {
  temp_double = std::move(other.temp_double);
}


Block4D Transformed4DBlock::inverse(double scaling_factor, 
    const std::tuple<const double*, const double*, const double*, const double*>
        coefficients,
    const std::tuple<double, double, double, double> transform_gains =
        std::make_tuple(1.0, 1.0, 1.0, 1.0)) {
  do_4d_transform(mPixelData, scaling_factor, false, coefficients, transform_gains);
  return Block4D(length, mPixelData);
}


std::vector<double> Transformed4DBlock::generic_4d_separable_transform_in_1d(const std::vector<double>& src_data,
    double weight, bool forward, const double* coefficients, 
    std::size_t max_a, std::size_t max_b, std::size_t max_c, std::size_t max_d, 
    std::size_t stride_a, std::size_t stride_b, std::size_t stride_c, std::size_t stride_d) const {

  // Create a temporary buffer to write the results into.
  std::vector<double> output_buffer(src_data.size());

  auto temp_initial = temp_double.data();
  auto temp_end = temp_initial + max_d;
  const bool use_padding = PaddingManager::enabled && (max_d & (max_d - 1)) != 0;

  auto total_a_stride = 0;
  for (std::size_t a = 0; a < max_a; ++a) {
    auto total_b_stride = 0;
    for (std::size_t b = 0; b < max_b; ++b) {
      auto stride = total_a_stride + total_b_stride;
      for (std::size_t c = 0; c < max_c; ++c) {
        // Read from this->data_double
        auto src_ptr = src_data.data() + stride;

        // Write to our temporary output_buffer
        auto dest_ptr = output_buffer.data() + stride;

        copy_values_to_temp(src_ptr, stride_d, max_d);

        if (use_padding) {
          PaddingManager::transform(temp_initial, dest_ptr, max_d, weight, stride_d, forward);
          stride += stride_c;
          continue;
        }

        for (std::size_t d = 0; d < max_d; ++d) {
          //when std::transform_reduce is available, it should be possible to
          //just swap std::inner_product by std::transform_reduce
          *dest_ptr = weight *
              std::inner_product(
                  temp_initial,  //initial position of the original array
                  temp_end,  //final position of the original array+1
                  coefficients +
                      d * max_d,  //initial position of the multiplication array (coefficients array)
                  0.0  //initial sum value
                  );
          dest_ptr += stride_d;
        }
        stride += stride_c;
      }
      total_b_stride += stride_b;
    }
    total_a_stride += stride_a;
  }

  return output_buffer;
}


void Transformed4DBlock::do_4d_transform(const std::vector<block4DElementType>& src_data, double scaling_factor, bool forward,
    const std::tuple<const double*, const double*, const double*, const double*> coefficients,
    const std::tuple<double, double, double, double> transform_weights) {

  std::vector<double> buffer(src_data.size());
  std::transform(src_data.begin(), src_data.end(), buffer.begin(),
                [](const auto& val) { return static_cast<double>(val); });


  std::size_t stride_u = 1;
  std::size_t stride_v = length.get_u();
  std::size_t stride_s = length.get_v() * length.get_u();
  std::size_t stride_t = length.get_s() * length.get_v() * length.get_u();

  using LF = LightFieldDimension;

  // //U, V, S, T
  buffer = std::move(generic_4d_separable_transform_in_1d(buffer, //using this function avoids performing an extra memcpy
      std::get<LF::U>(transform_weights), forward, std::get<LF::U>(coefficients),
      length.get_t(), length.get_s(), length.get_v(), length.get_u(),  //max vals
      stride_t,  //stride_a
      stride_s,  //stride_b
      stride_v,  //stride_c
      stride_u  //stride d
  ));

  buffer = std::move(generic_4d_separable_transform_in_1d(buffer, 
      std::get<LF::V>(transform_weights), forward, std::get<LF::V>(coefficients),
      length.get_t(), length.get_s(), length.get_u(), length.get_v(),
      stride_t,  //stride_a
      stride_s,  //stride_b
      stride_u,  //stride c
      stride_v  //stride_d
  ));

  buffer = std::move(generic_4d_separable_transform_in_1d(buffer, 
      std::get<LF::S>(transform_weights), forward, std::get<LF::S>(coefficients),
      length.get_t(), length.get_v(), length.get_u(), length.get_s(),
      stride_t,  //stride_a
      stride_v,  //stride_b
      stride_u,  //stride c
      stride_s  //stride_d
  ));

  buffer = std::move(generic_4d_separable_transform_in_1d(buffer, 
      std::get<LF::T>(transform_weights), forward, std::get<LF::T>(coefficients),
      length.get_s(), length.get_v(), length.get_u(), length.get_t(),
      stride_s,  //stride_a
      stride_v,  //stride_b
      stride_u,  //stride c
      stride_t  //stride_d
  ));

  this->mPixelData.resize(buffer.size());
  std::transform(buffer.begin(), buffer.end(), this->mPixelData.begin(),
                  [scaling_factor](const auto& val) {
                      return static_cast<block4DElementType>(std::round(val * scaling_factor));
                  });

}
