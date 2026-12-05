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

/** \file     LightFieldTransformMode.h
 *  \brief    A kind of light field from file to be used by 4DTM. 
 *  \details  This class is used in 4DTM to provide 4D Blocks from a Light field.
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-07-18
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDTRANSFORMMODE_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDTRANSFORMMODE_H__

#include "Lib/Part2/Common/LightfieldFromFile.h"
#include "Lib/Part2/Common/TransformMode/Block4D.h"
#include <omp.h>
#include <numeric>
#include "cppitertools/product.hpp"
#include "cppitertools/zip.hpp"
#include "Lib/Part2/Common/TransformMode/BorderBlocksPolicy.h"

template<typename T = uint16_t>
class LightFieldTransformMode : public LightfieldFromFile<T> {

protected:
  BorderBlocksPolicy border_blocks_policy = BorderBlocksPolicy::truncate;
  bool extension_lenghts_are_initialized = false; //!\todo improve the modeling of this
  bool needs_block_extension = false;
  std::tuple<uint32_t, uint32_t, uint32_t, uint32_t> extensions;
  std::tuple<bool, bool, bool, bool> extends_in_direction = {
      false, false, false, false};
  

 public:
  LightFieldTransformMode(const LightfieldIOConfiguration& configuration,
      ViewIOPolicy<T>&& view_io_policy = ViewIOPolicyLimitlessMemory<T>())
      : LightfieldFromFile<T>(configuration, std::move(view_io_policy)) {
  }


  void set_border_blocks_policy(const BorderBlocksPolicy& border_blocks_policy) {
    this->border_blocks_policy = border_blocks_policy;
  }


  /**
   * @brief      Constructs a new instance (decoder side).
   *
   * @param[in]  configuration       The configuration
   * @param[in]  number_of_channels  The number of channels
   * @param[in]  bits_per_sample     The bits per sample
   * @param      view_io_policy      The view i/o policy
   * 
   * \todo number_of_channels and bits_per_sample could be on LightfieldIOConfiguration. However, this means
   * only one constructor. How to know if encoder or decoder?
   */
  LightFieldTransformMode(const LightfieldIOConfiguration& configuration,
      std::size_t number_of_channels, std::size_t bits_per_sample,
      ViewIOPolicy<T>&& view_io_policy = ViewIOPolicyLimitlessMemory<T>())
      : LightfieldFromFile<T>(configuration, number_of_channels,
            bits_per_sample, std::move(view_io_policy)) {
  }


  virtual ~LightFieldTransformMode() = default;


  Block4D get_block_4D_from(const int channel,
      const LightfieldCoordinate<uint32_t>& coordinate_4d,
      const LightfieldDimension<uint32_t>& size);


  void set_block_4D_at(const Block4D& block_4d, const int channel,
      const LightfieldCoordinate<uint32_t>& coordinate_4d);


  /**
   * @brief      Gets the vector of positions in dimension.
   *
   * @param[in]  total_size  The total size of the lightfield in the dimension.
   * @param[in]  block_size  The 4D block size in the dimension.
   *
   * @return     The vector of positions in dimension.
   */
  std::vector<uint32_t> get_vector_of_positions_in_dimension(
      uint32_t total_size, uint32_t block_size) const {
    auto number_of_positions = static_cast<int>(
        std::ceil(total_size / static_cast<double>(block_size)));
    std::vector<uint32_t> positions(number_of_positions);
    positions.at(0) = 0;
    auto value = 0;
    std::generate(positions.begin() + 1, positions.end(),
        [&value, block_size] { return value += block_size; });
    return positions;
  }


void initialize_extension_lengths(const LightfieldDimension<uint32_t>& block_4d_dimension) {
  if (extension_lenghts_are_initialized) {
    return;
  }

  const auto& [number_of_vertical_views, number_of_horizontal_views,
                  mNumberOfViewLines, mNumberOfViewColumns] =
      *this->lightfield_dimension;
  const auto& [transform_length_t, transform_length_s, transform_length_v,
                  transform_length_u] = block_4d_dimension;


  auto extension_length_t = number_of_vertical_views % transform_length_t;
  auto extension_length_s = number_of_horizontal_views % transform_length_s;
  auto extension_length_v = mNumberOfViewLines % transform_length_v;
  auto extension_length_u = mNumberOfViewColumns % transform_length_u;

  if (extension_length_t != 0) {
    needs_block_extension = true;
    std::get<0>(extends_in_direction) = true;
  }
  if (extension_length_s != 0) {
    needs_block_extension = true;
    std::get<1>(extends_in_direction) = true;
  }
  if (extension_length_v != 0) {
    needs_block_extension = true;
    std::get<2>(extends_in_direction) = true;
  }
  if (extension_length_u != 0) {
    needs_block_extension = true;
    std::get<3>(extends_in_direction) = true;
  }

  extensions = {extension_length_t, extension_length_s, extension_length_v,
      extension_length_u};

  extension_lenghts_are_initialized = true;
}

   /**
   * @brief      Gets the block coordinates and sizes used to iterate over.
   *
   * @return     The block coordinates and sizes.
   */
  auto get_block_coordinates_sizes_and_indices(const LightfieldDimension<uint32_t>& block_4d_dimension) {
    const auto& [LF_T, S, V, U] = *this->lightfield_dimension;
    const auto& [BLOCK_SIZE_t, BLOCK_SIZE_s, BLOCK_SIZE_v, BLOCK_SIZE_u] =
        block_4d_dimension;

    auto t_coordinates = get_vector_of_positions_in_dimension(LF_T, BLOCK_SIZE_t);
    auto s_coordinates = get_vector_of_positions_in_dimension(S, BLOCK_SIZE_s);
    auto v_coordinates = get_vector_of_positions_in_dimension(V, BLOCK_SIZE_v);
    auto u_coordinates = get_vector_of_positions_in_dimension(U, BLOCK_SIZE_u);


    auto t_sizes = std::vector<uint32_t>(t_coordinates.size(), BLOCK_SIZE_t);
    auto s_sizes = std::vector<uint32_t>(s_coordinates.size(), BLOCK_SIZE_s);
    auto v_sizes = std::vector<uint32_t>(v_coordinates.size(), BLOCK_SIZE_v);
    auto u_sizes = std::vector<uint32_t>(u_coordinates.size(), BLOCK_SIZE_u);


    auto number_of_colour_channels = this->get_number_of_channels_in_view();

    auto channels_vector =
        std::vector<uint16_t>(number_of_colour_channels);
    std::iota(channels_vector.begin(), channels_vector.end(), 0);


    // const auto& boder_blocks_policy = this->get_border_blocks_policy();
    if (border_blocks_policy != BorderBlocksPolicy::padding) {
      if (std::get<0>(extends_in_direction)) {
        t_sizes.back() = LF_T % BLOCK_SIZE_t;
      }
      if (std::get<1>(extends_in_direction)) {
        s_sizes.back() = S % BLOCK_SIZE_s;
      }
      if (std::get<2>(extends_in_direction)) {
        v_sizes.back() = V % BLOCK_SIZE_v;
      }
      if (std::get<3>(extends_in_direction)) {
        u_sizes.back() = U % BLOCK_SIZE_u;
      }
    }

    auto&& coordinates_iter = iter::product(
        t_coordinates, s_coordinates, v_coordinates, u_coordinates);

    auto&& sizes_iter = iter::product(t_sizes, s_sizes, v_sizes, u_sizes);

    auto coordinates_vector =
        std::vector<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>>(
            coordinates_iter.begin(), coordinates_iter.end());
            
    auto sizes_vector =
        std::vector<std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>>(
            sizes_iter.begin(), sizes_iter.end());

    auto&& zip_iter = iter::zip(coordinates_vector, sizes_vector);


    auto&& with_channel = iter::product(zip_iter, channels_vector);

    auto indices_vector =
        std::vector<uint64_t>(t_coordinates.size()*s_coordinates.size()*v_coordinates.size()*u_coordinates.size()*number_of_colour_channels);
    std::iota(indices_vector.begin(), indices_vector.end(), 0);

    auto&& with_channel_and_count = iter::zip(with_channel, indices_vector);


    std::vector<std::tuple<LightfieldCoordinate<uint32_t>,
        LightfieldDimension<uint32_t>, uint16_t, uint64_t>>
        ret_vect;


    std::transform(with_channel_and_count.begin(), with_channel_and_count.end(),
        std::back_inserter(ret_vect), [](const auto&& in) {
          const auto& [coordinate_size_and_channel, index] = in;
          const auto& [coordinate_and_size, channel] = coordinate_size_and_channel;
          const auto& [coordinate, size] = coordinate_and_size;
          return std::make_tuple(coordinate, size, channel, index);
        });

    return ret_vect;

  }

};


template<typename T>
Block4D LightFieldTransformMode<T>::get_block_4D_from(const int channel,
    const LightfieldCoordinate<uint32_t>& coordinate_4d,
    const LightfieldDimension<uint32_t>& size) {
  auto block = Block4D(size);
  #pragma omp critical
  {   //the entire method is in a critical section..
  const auto& [t_initial, s_initial, v_initial, u_initial] = coordinate_4d;
  const auto [t_max, s_max, v_max, u_max] = coordinate_4d + size;
  auto c = 0;
  bool has_invalid_coordinates = false;
  for (auto t = t_initial; t < t_max; ++t) {
    for (auto s = s_initial; s < s_max; ++s) {
      // std::cout << "getting block from " << t << ", " << s << ", channel "
      //           << channel << std::endl;
      //! \todo Check this for errors
      if (this->is_coordinate_valid({t, s, v_initial, u_initial})) {
        const auto& image_channel =
            this->get_image_at({t, s}).get_channel(channel);
        for (auto v = v_initial; v < v_max; ++v) {
          for (auto u = u_initial; u < u_max; ++u) {
            // std::cout << t << ", " << s << ", " << v << ", " << u << std::endl;
            if (this->is_coordinate_valid({t, s, v, u})) {
              //! \todo create a method for using memcpy in this situation
              block.mPixelData[c++] = image_channel[v][u];
            } else {
              has_invalid_coordinates = true;
              block.mPixelData[c++] = 0;
            }
          }
        }
      } else {
        for (auto v = v_initial; v < v_max; ++v) {
          for (auto u = u_initial; u < u_max; ++u) {
            has_invalid_coordinates = true;
            // ++c;
            block.mPixelData[c++] = 0;
          }
        }
      }
    }
  }


  if (has_invalid_coordinates) {
    uint32_t last_valid_t = 0;
    auto t = t_initial;
    while (this->is_coordinate_valid({t, s_initial, v_initial, u_initial}) &&
           t < t_max) {
      ++t;
      ++last_valid_t;
    }

    uint32_t last_valid_s = 0;
    auto s = s_initial;
    while (this->is_coordinate_valid({t_initial, s, v_initial, u_initial}) &&
           s < s_max) {
      ++s;
      ++last_valid_s;
    }

    uint32_t last_valid_v = 0;
    auto v = v_initial;
    while (this->is_coordinate_valid({t_initial, s_initial, v, u_initial}) &&
           v < v_max) {
      ++v;
      ++last_valid_v;
    }

    uint32_t last_valid_u = 0;
    auto u = u_initial;
    while (this->is_coordinate_valid({t_initial, s_initial, v_initial, u}) &&
           u < u_max) {
      ++u;
      ++last_valid_u;
    }
    //TODO: check the need for this ifdef...
#ifdef _WIN32
    LightfieldCoordinate<int> c(
        last_valid_t - 1, last_valid_s - 1, last_valid_v - 1, last_valid_u - 1);
    block.extend(c);
#else
    block.extend({last_valid_t - 1, last_valid_s - 1, last_valid_v - 1, last_valid_u - 1});
#endif
  }

  }
  return block;
}

template<typename T>
void LightFieldTransformMode<T>::set_block_4D_at(const Block4D& block_4d,
    const int channel, const LightfieldCoordinate<uint32_t>& coordinate_4d) {
  const auto& [t_initial, s_initial, v_initial, u_initial] = coordinate_4d;
  const auto [t_max, s_max, v_max, u_max] =
      coordinate_4d + block_4d.get_dimension();
  auto c = 0;
  for (auto t = t_initial; t < t_max; ++t) {
    for (auto s = s_initial; s < s_max; ++s) {
      if (this->is_coordinate_valid({t, s, v_initial, u_initial})) {
        auto& image_channel = this->get_image_at({t, s}).get_channel(channel);
        for (auto v = v_initial; v < v_max; ++v) {
          for (auto u = u_initial; u < u_max; ++u) {
            if (this->is_coordinate_valid({t, s, v, u})) {
              image_channel[v][u] = block_4d.mPixelData[c++];
            } else {
              ++c;
            }
          }
        }
      } else {
        for (auto v = v_initial; v < v_max; ++v) {
          for (auto u = u_initial; u < u_max; ++u) {
            ++c;
          }
        }
      }
    }
  }
}

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_LIGHTFIELDTRANSFORMMODE_H__ */