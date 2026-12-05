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

/** \file     PGMBinaryFile.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2019-05-07
 */

#include "Lib/Utils/Image/PGMBinaryFile.h"
#include "Lib/Utils/Stream/BinaryTools.h"
#include "Lib/Utils/Image/Metrics.h"


inline void correct_endianess(
    std::vector<std::tuple<uint16_t, uint16_t, uint16_t>>& pixel_vector) {
  if constexpr (BinaryTools::using_little_endian()) {
    for (auto& pixel : pixel_vector) {
      pixel = std::apply(
          [](auto... x) { return std::make_tuple((x << 8) | (x >> 8)...); },
          pixel);
    }
  }
}


inline void correct_endianess(
  std::vector<uint16_t>& sample_vector) {
    auto changed_endian = sample_vector; //copy?
    for (auto& sample : changed_endian) {
      sample = (sample << 8) | (sample >> 8);
    }
    auto score_original = Metrics::get_simple_smoothness_score(sample_vector);
    auto score_changed = Metrics::get_simple_smoothness_score(changed_endian);
    std::cout << "Original: " << score_original << std::endl;
    std::cout << "Changed: " << score_changed << std::endl;
    if (score_changed < score_original) {
      std::memcpy(sample_vector.data(), changed_endian.data(), sample_vector.size()*sizeof(uint16_t));
    }

  // if constexpr (BinaryTools::using_little_endian()) {
  //   for (auto& sample : sample_vector) {
  //     sample = sample; //(sample << 8) | (sample >> 8);
  //   }
  //   std::cout << "Heyta!" << std::endl;
  // }
}


template<typename T>
std::unique_ptr<GrayScaleImage<T>> PGMBinaryFile::read_gray_image_patch(
    std::pair<std::size_t, std::size_t> origin,
    std::pair<std::size_t, std::size_t> length) {
  if (file.is_open()) {
    auto patch_width = std::get<1>(length);
    auto patch_height = std::get<0>(length);
    auto patch_image = std::make_unique<GrayScaleImage<T>>(
        patch_width, patch_height, get_number_of_bits_per_pixel());
    

    std::vector<T> gray_vector(patch_width);
    std::streamoff vertical_offset(
        std::get<0>(origin) * width * sizeof(T));
    std::streamoff offset_in_image(
        vertical_offset + std::get<1>(origin) * sizeof(T));

    std::streamoff offset = raster_begin + offset_in_image;
    file.seekg(offset, std::ios::beg);

    auto number_of_bytes_to_read =
        gray_vector.capacity() * sizeof(T);
    auto file_stride = std::streamoff(
        sizeof(T) * width - number_of_bytes_to_read);

    for (decltype(patch_height) i = 0; i < patch_height; ++i) {
      file.read(
          reinterpret_cast<char*>(gray_vector.data()), number_of_bytes_to_read);
      file.seekg(file_stride, std::ios::cur);

      if constexpr (std::is_same<T, uint16_t>()) {
        correct_endianess(gray_vector);
      }
      
      std::memcpy(patch_image->get_channel(0).data(), gray_vector.data(), sizeof(T)*gray_vector.size());
    }
    return patch_image;
  }
  std::cerr << "Unable to open file..." << std::endl;
  exit(2);
}


std::variant<std::unique_ptr<Image<uint8_t>>, std::unique_ptr<Image<uint16_t>>>
PGMBinaryFile::read_image_patch(std::pair<std::size_t, std::size_t> origin,
    std::pair<std::size_t, std::size_t> length) {
  if (!file.is_open()) {
    file.open(filename, std::ios::binary | std::ios::in);
  }
  if (max_value < 256) {
    return read_gray_image_patch<uint8_t>(origin, length);
  }
  return read_gray_image_patch<uint16_t>(origin, length);
}


template<typename T>
std::unique_ptr<GrayScaleImage<T>> PGMBinaryFile::read_full_gray_image() {
  static_assert(std::is_same<T, uint8_t>() || std::is_same<T, uint16_t>(),
      "Binary PGM only supports uint8_t and uint16_t types");
  if (file.is_open()) {
    auto image = std::make_unique<GrayScaleImage<T>>(
        width, height, this->get_number_of_bits_per_pixel());
    std::vector<T> gray_vector(
        image->get_number_of_pixels_per_channel());
    file.seekg(raster_begin);

    /* Equivalent to */
    file.read(reinterpret_cast<char*>(gray_vector.data()), gray_vector.size() * sizeof(T));

    if (!file) {
      std::cerr << "Expecting "
                << image->get_number_of_pixels_per_channel() *
                       sizeof(T)
                << " bytes." << std::endl;
      std::cerr << "Read only " << file.gcount() << std::endl;
    }

    if constexpr (std::is_same<T, uint16_t>()) {
      correct_endianess(gray_vector);
    }

    std::memcpy(image->get_channel(0).data(), gray_vector.data(), gray_vector.size() * sizeof(T));

    return image;
  }
  std::cerr << "Unable to open file..." << std::endl;
  exit(2);
}

template std::unique_ptr<GrayScaleImage<uint16_t>> PGMBinaryFile::read_full_gray_image<uint16_t>();


std::variant<std::unique_ptr<Image<uint8_t>>, std::unique_ptr<Image<uint16_t>>>
PGMBinaryFile::read_full_image() {
  if (!file.is_open()) {
    file.open(filename, std::ios::binary | std::ios::in);
  }
  if (max_value < 256) {
    return read_full_gray_image<uint8_t>();
  }
  return read_full_gray_image<uint16_t>();
}