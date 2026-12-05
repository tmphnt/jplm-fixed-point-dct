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

/** \file     ImageFile.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-05-01
 */

#ifndef JPLM_LIB_UTILS_IMAGE_IMAGEFILE_H__
#define JPLM_LIB_UTILS_IMAGE_IMAGEFILE_H__

#include <inttypes.h>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "ho-hashlibpp.h"

#include "Lib/Utils/Image/ImageExceptions.h"

//! \todo  Implement other types of image file to allow easy reading
//! like PGM, PNG, BMP, etc
/**
 * \brief Supported Image File Types. Only PixelMap and PGX are currently supported.
 * 
 */
enum class ImageFileType { PixelMap = 0, PGX = 1 };


class ImageFile {
 protected:
  ImageFileType type;
  std::string filename;
  std::fstream file;
  std::streampos raster_begin;  // should be const..
  
  std::size_t width = 0;  //is this valid?
  std::size_t height = 0;
  //! \todo: check if useful to add bpp (bits per sample)


 public:

  /**
   * \brief Construct a new Image File object
   * 
   * \param type 
   * \param file_name 
   */
  ImageFile(const ImageFileType& type, const std::filesystem::path& file_name)
      : ImageFile(type, file_name.string()){};


  ImageFile(const ImageFile& other) = delete;


  /**
   * \brief      Move constructor of the ImageFile object.
   *
   * \param      other  The other
   * \todo       Find how to implement move avoiding object slicing
   */
  ImageFile(ImageFile&& other) {
    std::swap(type, other.type);
    std::swap(filename, other.filename);
    std::swap(raster_begin, other.raster_begin);
    std::swap(width, other.width);
    std::swap(height, other.height);
    std::swap(file, other.file);
  }


  /**
   * \brief Construct a new Image File object
   * 
   * \param type ImageFileType of the Image File (PPM or PGX)
   * \param file_name String with the Image File file name
   * \param raster_begin Position in the stream where the image data begins
   * \param width Width of the image
   * \param height Height of the image
   */
  ImageFile(const ImageFileType& type, 
            const std::string& file_name, 
            const std::streampos raster_begin = 0, 
            std::size_t width = 0, 
            std::size_t height = 0)
      : type(type), filename(file_name), raster_begin(raster_begin),
        width(width), height(height) {
  };


  /**
   * \brief      Destroys the object. 
   * \details    Because the ImageFile object holds a istream, if it is open it needs to be closed.
   * 
   * \todo Check if the destructor of a base class is always executed or must be explicitly called in a derived class
   */
  virtual ~ImageFile();


  /**
   * \brief      Gets the width of the image contained in the file.
   *
   * \return     The width.
   */
  auto get_width() const noexcept {
    return width;
  }


  /**
   * \brief      Gets the height of the image contained in the file.
   *
   * \return     The height.
   */
  auto get_height() const noexcept {
    return height;
  }


  /**
   * \brief      Gets the raster begin, i.e., the position where the image data starts in the file.
   *
   * \return     The raster begin.
   */
  auto get_raster_begin() const {
    return raster_begin;
  }


  /**
   * \brief      Gets the type of the image file.
   *
   * \return     The type.
   */
  auto get_type() const noexcept {
    return type;
  }


  /**
   * \brief Get the Image file name .
   * 
   * \return The file name.
   */
  auto get_filename() const noexcept {
    return filename;
  }


  /**
   * \brief      Gets the view checksum.
   *
   * \return     The hash.
   */
  std::string get_hash() const {
    auto hash = std::string("");
    std::ifstream file(filename, std::ios::in | std::ios::binary);
    if (file) {
      hash = HO_Hashlibpp::MD5(file);
    }
    file.close();
    return hash;
  }


  /**
   * \brief Opens the Image File
   * 
   */
  void open();


  /**
  * \brief      Check the validity of the image from its filename
  *
  * \param[in]  filename  The filename
  */
  static void check(const std::string& filename);


  //! \todo image file must have a read_image and write_image functions
};

#endif /* end of include guard: JPLM_LIB_UTILS_IMAGE_IMAGEFILE_H__ */