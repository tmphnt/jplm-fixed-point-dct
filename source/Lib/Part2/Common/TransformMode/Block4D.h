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

/** \file     Block4D.h
 *  \brief    
 *  \details  
 *  \author   Murilo Bresciani
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-12-09
 *  \note     This file must be updated by a new implementation of 4D Block
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_BLOCK4D_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_BLOCK4D_H__

#include <algorithm>
#include <cstdint>
#include <cstring>  //used for memcpy
#include <functional>
#include <iostream>
#include <math.h>
#include <memory>
#include <stdlib.h>
#include <stdio.h>
#include <vector>

#include "Lib/Part2/Common/LightfieldDimension.h"


#ifndef block4DElementType
#define block4DElementType int32_t
#endif

enum ExtensionMethod {
  SHRINK_TO_FIT,
  ZERO_PADDING,
  REPEAT_LAST,
  CYCLIC,
  EXTENDED_DCT,
  TRANSFORM_DOMAIN_ZERO_PADDING,
  MEAN_VALUE,
  NONE
};

enum LightFieldDimension {
  T = 0,
  S,
  V,
  U
};  //cannot place this in LightField because it creates a circular dependency :(

class Block4D {
 private:
  void set_strides();


  void extend_u(uint32_t position_u);


  void extend_v(uint32_t position_v);


  void extend_s(uint32_t position_s);


  void extend_t(uint32_t position_t);

  
  void copy_sub_block_from(const Block4D& B, uint32_t source_offset_t,
      uint32_t source_offset_s, uint32_t source_offset_v,
      uint32_t source_offset_u, uint32_t target_offset_t = 0,
      uint32_t target_offset_s = 0, uint32_t target_offset_v = 0,
      uint32_t target_offset_u = 0);


 public:
  std::size_t stride_t;
  
  
  std::size_t stride_s;
  

  std::size_t stride_v;

  
  LightfieldDimension<uint32_t> length;

  
  std::vector<block4DElementType> mPixelData; /*!< pointer to a linear array of pixel data */


  Block4D(const LightfieldDimension<uint32_t>& length, const std::vector<block4DElementType>& data) : length(length), mPixelData(data) {
    assert(mPixelData.size() == length.get_number_of_pixels_per_lightfield());
    set_strides();
  }


  Block4D() = delete;


  Block4D(Block4D&& other);  //move constructor

  
  //constructor that enables the copy of a partition of other block
  template<typename T0, typename T1>
  Block4D(const Block4D& other, 
    const LightfieldDimension<T0>& length, 
    const LightfieldCoordinate<T1>& offset) : Block4D(length) {
      const auto& [offset_t, offset_s, offset_v, offset_u] = offset; 
      this->copy_sub_block_from(other, {offset_t, offset_s, offset_v, offset_u});
  }
    
    
  template<typename T>
  Block4D(const LightfieldDimension<T>& block_length) : length(block_length) {
    set_strides();
    mPixelData = std::vector<block4DElementType>(length.get_number_of_pixels_per_lightfield());
  }

  
  Block4D(const Block4D& other) = delete;


  Block4D(Block4D& other) = delete;
  
  
  ~Block4D() = default;


  void set_length(const LightfieldDimension<uint32_t>& length);


  LightfieldDimension<uint32_t> get_dimension() const {
    return length;
  }


  LightfieldDimension<std::size_t> get_strides() const {
    return {stride_t, stride_s, stride_v, 1};
  }


  std::size_t get_linear_position(
      const LightfieldCoordinate<uint32_t>& position) const;


  block4DElementType get_pixel_at(
      const LightfieldCoordinate<uint32_t>& position) const;

  
  Block4D& set_sample_at(const block4DElementType sample_value, const LightfieldCoordinate<uint32_t>& position);


  std::size_t get_number_of_elements() const;


  void swap_data_with(Block4D& other);


  void copy_sub_block_from(const Block4D& B,
      const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>&
          source_offsets,
      const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>&
          target_offsets = {0, 0, 0, 0});

  
  template<typename T>
  void copy_sub_block_from(const Block4D& B, 
        const LightfieldCoordinate<T>& source_offsets,
        const LightfieldCoordinate<T>& target_offsets = {0,0,0,0}) {
      
      const auto& [source_t, source_s, source_v, source_u] = source_offsets;
      const auto& [target_t, target_s, target_v, target_u] = target_offsets;
      this->copy_sub_block_from(B, {source_t, source_s, source_v, source_u}, 
                                   {target_t, target_s, target_v, target_u});
  }


  void extend(ExtensionMethod extensionMethod, uint32_t extensionLength,
      LightFieldDimension direction);


  //\todo check if possible to implement using variadic template
  void extend(const LightfieldCoordinate<uint32_t>& last_valid) {
    if (last_valid.get_t() < length.get_t()) {
      extend_t(last_valid.get_t());
    }
    if (last_valid.get_s() < length.get_s()) {
      extend_s(last_valid.get_s());
    }
    if (last_valid.get_v() < length.get_v()) {
      extend_v(last_valid.get_v());
    }
    if (last_valid.get_u() < length.get_u()) {
      extend_u(last_valid.get_u());
    }
  }


  void clip(block4DElementType minValue, block4DElementType maxValue);


  bool has_equal_size(const Block4D& other) const;


  template<typename T>
  bool has_equal_size(const LightfieldDimension<T>& lenght) const {
    return this->length == lenght;
  }


  void fill_with_zeros();


  void scale(const double scale_factor) {
    (*this)*=scale_factor;
  }


  friend std::ostream& operator<<(std::ostream& stream, const Block4D& block);

    
  Block4D& operator+=(int const& value);


  Block4D& operator-=(int const& value);


  Block4D& operator*=(double const& value);


  Block4D& operator/=(double const& value);

  
  void operator=(const Block4D& other);  //copy


  Block4D& operator=(Block4D&& other);  //move assignment
};

std::ostream& operator<<(std::ostream& o_stream, const Block4D& block);


#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_BLOCK4D_H__ */