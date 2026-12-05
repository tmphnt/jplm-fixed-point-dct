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


/** \file     Block4D.cpp
 *  \brief    
 *  \details  
 *  \author    Murilo Bresciani
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2019-09-26
 */


#include "Lib/Part2/Common/TransformMode/Block4D.h"

/*******************************************************************************/
/*                         Block4D class methods                               */
/*******************************************************************************/


std::size_t Block4D::get_number_of_elements() const {
  return mPixelData.size();
}


void Block4D::set_strides() {
  stride_v = length.get_u();
  stride_s = length.get_u() * length.get_v();
  stride_t = length.get_u() * length.get_v() * length.get_s();
}


void Block4D::set_length(const LightfieldDimension<uint32_t>& length) {
    mPixelData.resize(length.get_number_of_pixels_per_lightfield());
  this->length = length;
  set_strides();
}


Block4D& Block4D::operator+=(int const& value) {
  std::transform(mPixelData.begin(), mPixelData.end(), mPixelData.begin(),
      [value](block4DElementType a) -> block4DElementType { return a + value; });
  return *this;
}


Block4D& Block4D::operator-=(int const& value) {
  std::transform(mPixelData.begin(), mPixelData.end(), mPixelData.begin(),
      [value](block4DElementType a) -> block4DElementType { return a - value; });
  return *this;
}


Block4D& Block4D::operator*=(double const& value) {
  std::transform(mPixelData.begin(), mPixelData.end(), mPixelData.begin(),
      [value](block4DElementType a) -> block4DElementType { return std::round(a * value); });
  return *this;
}


Block4D& Block4D::operator/=(double const& value) {
  std::transform(mPixelData.begin(), mPixelData.end(), mPixelData.begin(),
      [value](block4DElementType a) -> block4DElementType { return std::round(a / value); });
  return *this;
}


void Block4D::operator=(const Block4D& other) {
  if (this != &other) {
    length = other.length;
    set_strides();
    mPixelData = other.mPixelData;
  }
}


//move assignment
Block4D& Block4D::operator=(Block4D&& other) {
  if (&other == this)
    return *this;
  //getting ownership over pointers
  this->length = other.length;
  set_strides();
  this->mPixelData = std::move(other.mPixelData);
  return *this;
}


void Block4D::swap_data_with(Block4D& other) {  //assumes the sizes are equal...
  auto& old_len = this->length;
  this->length = other.length;
  other.length = old_len;
  this->set_strides();
  other.set_strides();
  std::swap(mPixelData, other.mPixelData);
}


//move constructor
Block4D::Block4D(Block4D&& other) : length(other.get_dimension()) {
  mPixelData = std::move(other.mPixelData);
  set_strides();
}


bool Block4D::has_equal_size(const Block4D& other) const {
  return has_equal_size(other.get_dimension());
}


void Block4D::copy_sub_block_from(const Block4D& other, uint32_t source_offset_t,
    uint32_t source_offset_s, uint32_t source_offset_v,
    uint32_t source_offset_u, uint32_t target_offset_t,
    uint32_t target_offset_s, uint32_t target_offset_v,
    uint32_t target_offset_u) {
  /*! copy data from the 4DBlock B starting from pixel position at source_offset_t, source_offset_s, source_offset_v and source_offset_u
 to the THIS 4DBlock starting from pixel position at target_offset_t, target_offset_s, target_offset_v and target_offset_u */
  const auto& [m_length_t, m_length_s, m_length_v, m_length_u] = length;
  const auto& [o_length_t, o_length_s, o_length_v, o_length_u] = other.get_dimension();
  //\todo symplify this code
  auto length_t = static_cast<uint32_t>(std::min(m_length_t - target_offset_t, o_length_t - source_offset_t));
  auto length_s = static_cast<uint32_t>(std::min(m_length_s - target_offset_s, o_length_s - source_offset_s));
  auto length_v = static_cast<uint32_t>(std::min(m_length_v - target_offset_v, o_length_v - source_offset_v));
  auto length_u = static_cast<uint32_t>(std::min(m_length_u - target_offset_u, o_length_u - source_offset_u));
  for (uint32_t index_t = 0; index_t < length_t; ++index_t) {
    for (uint32_t index_s = 0; index_s < length_s; ++index_s) {
      for (uint32_t index_v = 0; index_v < length_v; ++index_v) {
        auto dest   = mPixelData.data() + get_linear_position({index_t + target_offset_t, index_s + target_offset_s, index_v + target_offset_v, target_offset_u});
        auto source = other.mPixelData.data() + other.get_linear_position({index_t + source_offset_t, index_s + source_offset_s, index_v + source_offset_v, source_offset_u});
        std::memcpy(dest, source, length_u * sizeof(block4DElementType));
      }
    }
  }
}


void Block4D::copy_sub_block_from(const Block4D& other,
    const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>&
        source_offsets,
    const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>&
        target_offsets) {
  using LF = LightFieldDimension;
  copy_sub_block_from(other, std::get<LF::T>(source_offsets),
      std::get<LF::S>(source_offsets), std::get<LF::V>(source_offsets),
      std::get<LF::U>(source_offsets), std::get<LF::T>(target_offsets),
      std::get<LF::S>(target_offsets), std::get<LF::V>(target_offsets),
      std::get<LF::U>(target_offsets));
}


/*! Sets every pixel of this block to zero */
void Block4D::fill_with_zeros() {
  std::memset(mPixelData.data(), 0, length.get_number_of_pixels_per_lightfield() * sizeof(block4DElementType));
}


void Block4D::extend(ExtensionMethod extensionMethod, uint32_t extensionlength,
    LightFieldDimension direction) {
  if (extensionMethod == REPEAT_LAST) {
    switch (direction) {
      case LightFieldDimension::T:
        extend_t(extensionlength - 1);
        return;
      case LightFieldDimension::S:
        extend_s(extensionlength - 1);
        return;
      case LightFieldDimension::V:
        extend_v(extensionlength - 1);
        return;
      case LightFieldDimension::U:
        extend_u(extensionlength - 1);
        return;
    }
  }
  if (extensionMethod == CYCLIC) {
    switch (direction) {
      case LightFieldDimension::T:
        copy_sub_block_from(*this, 0, 0, 0, 0, extensionlength, 0, 0, 0);
        return;
      case LightFieldDimension::S:
        copy_sub_block_from(*this, 0, 0, 0, 0, 0, extensionlength, 0, 0);
        return;
      case LightFieldDimension::V:
        copy_sub_block_from(*this, 0, 0, 0, 0, 0, 0, extensionlength, 0);
        return;
      case LightFieldDimension::U:
        copy_sub_block_from(*this, 0, 0, 0, 0, 0, 0, 0, extensionlength);
        return;
    }
  }
}


//The extend function could be more efficient if using raw pointer access
void Block4D::extend_u(uint32_t position_u) {
  /*! extend this block by repeating the pixel at position_u in the u dimension from that position to the end of the block*/
  if (position_u >= length.get_u() - 1) {
    return;
  }
  auto number_of_elements_to_fill = length.get_u() - 1 - position_u;
  for (const auto& [t,s,v] : length.get_3d_iterator()){
    const auto& value_to_repeat = get_pixel_at({t, s, v, position_u});
    auto start_index = get_linear_position({t, s, v, position_u + 1});
    std::fill_n(mPixelData.begin() + start_index, number_of_elements_to_fill, value_to_repeat);
  }
}


void Block4D::extend_v(uint32_t position_v) {
  /*! extend this block by repeating the pixel at position_v in the v dimension from that position to the end of the block*/
  const auto& [length_t, length_s, length_v, length_u] = length;
  if (position_v >= length_v - 1) {
    return;
  }
  const auto elements_to_copy = length_u;
  for (auto t = uint32_t{0}; t < length_t; ++t) {
    for (auto s = uint32_t{0}; s < length_s; ++s) {
      const auto source_offset = get_linear_position({t, s, position_v, 0});
      for (auto v = uint32_t{position_v + 1}; v < length_v; ++v) {
        const auto dest_offset = get_linear_position({t, s, v, 0});
        std::memcpy(mPixelData.data() + dest_offset, mPixelData.data() + source_offset, elements_to_copy * sizeof(block4DElementType));
      }
    }
  }
}


void Block4D::extend_s(uint32_t position_s) {
  const auto& [length_t, length_s, length_v, length_u] = length;
  /*! extend this block by repeating the pixel at position_s in the s dimension from that position to the end of the block*/
  if (position_s >= length_s - 1) {
    return;
  }
  const auto elements_to_copy = length_v * length_u; // A full (v, u) plane
  for (auto t = uint32_t{0}; t < length_t; ++t) {
    const auto source_offset = get_linear_position({t, position_s, 0, 0});
    for (auto s = uint32_t{position_s + 1}; s < length_s; ++s) {
      for (auto v = uint32_t{0}; v < length_v; ++v) {
        const auto dest_offset = get_linear_position({t, s, 0, 0});
        std::memcpy(mPixelData.data() + dest_offset, mPixelData.data() + source_offset, elements_to_copy * sizeof(block4DElementType));
      }
    }
  }
}


void Block4D::extend_t(uint32_t position_t) {
  const auto& [length_t, length_s, length_v, length_u] = length;
  /*! extend this block by repeating the pixel at position_t in the t dimension from that position to the end of the block*/
  if (position_t >= length_t - 1) {
    return;
  }
  const auto elements_to_copy = stride_t; // stride_t is (s * v * u)
  const auto source_offset = get_linear_position({position_t, 0, 0, 0});
  for (auto t = uint32_t{position_t + 1}; t < length_t; ++t) {
    const auto dest_offset = get_linear_position({t, 0, 0, 0});
    std::memcpy(mPixelData.data() + dest_offset, mPixelData.data() + source_offset, elements_to_copy * sizeof(block4DElementType));
  }

}


void Block4D::clip(block4DElementType minValue, block4DElementType maxValue) {
  /*! restrict pixels values to the interval [minValue, maxValue] */
  std::transform(mPixelData.begin(), mPixelData.end(), mPixelData.begin(),
      [minValue, maxValue](block4DElementType value) -> block4DElementType {
        return std::clamp(value, minValue, maxValue);
      });
}


std::size_t Block4D::get_linear_position(
    const LightfieldCoordinate<uint32_t>& position) const {
  return position.get_t() * stride_t + position.get_s() * stride_s +
         position.get_v() * stride_v + position.get_u();
}


block4DElementType Block4D::get_pixel_at(
    const LightfieldCoordinate<uint32_t>& position) const {
  return mPixelData[get_linear_position(position)];
}


Block4D& Block4D::set_sample_at(const block4DElementType sample_value, const LightfieldCoordinate<uint32_t>& position) {
  mPixelData[get_linear_position(position)] = sample_value;
  return *this;
}


std::ostream& operator<<(std::ostream& o_stream, const Block4D& block) {
  const auto& [length_t, length_s, length_v, length_u] = block.get_dimension();
  o_stream << "## Block4D ##" << std::endl;
  for (auto t = decltype(length_t){0}; t < length_t; ++t) {
    for (auto s = decltype(length_s){0}; s < length_s; ++s) {
      for (auto v = decltype(length_v){0}; v < length_v; ++v) {
        for (auto u = decltype(length_u){0}; u < length_u; ++u) {
          o_stream << block.get_pixel_at({t, s, v, u}) << " ";
        }
        o_stream << std::endl;
      }
      o_stream << std::endl;
    }
    o_stream << std::endl;
  }
  // for(auto i=decltype(block.number_of_elements){0}; i<block.number_of_elements;++i) {
  //   o_stream << i << ": " << block.mPixelData[i] << "\n";
  // }
  o_stream << "END Block4D" << std::endl;
  return o_stream;
}