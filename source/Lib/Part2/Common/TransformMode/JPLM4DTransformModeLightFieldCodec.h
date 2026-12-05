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

/** \file     JPLM4DTransformModeLightFieldCodec.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-07-31
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_JPLM4DTRANSFORMMODELIGHTFIELDCODEC_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_JPLM4DTRANSFORMMODELIGHTFIELDCODEC_H__

#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <omp.h>
#include <thread>

#include "Lib/Common/ProgressFor.h"
#include "Lib/Common/Boxes/Generic/ContiguousCodestreamBox.h"

#include "Lib/Part2/Common/JPLMLightFieldCodec.h"
#include "Lib/Part2/Common/TransformMode/BorderBlocksPolicy.h"
#include "Lib/Part2/Common/TransformMode/CodestreamPointerSetMarkerSegment.h"
#include "Lib/Part2/Common/TransformMode/CommonExceptions.h"
#include "Lib/Part2/Common/TransformMode/DCT4DCoefficientsManager.h"
#include "Lib/Part2/Common/TransformMode/LightFieldTransformMode.h"

#include "Lib/Utils/Image/ColorSpaces.h"

#include "cppitertools/product.hpp"
#include "cppitertools/zip.hpp"


template<typename PelType = uint16_t>
class JPLM4DTransformModeLightFieldCodec
    : public virtual JPLMLightFieldCodec<PelType> {
 protected:
  bool is_possible_to_paralelize = false;
  uint32_t number_of_colour_components = 3;
  LightfieldDimension<uint32_t> lightfield_dimension;
  LightfieldDimension<uint32_t> block_4d_dimension;
  const JPLMConfiguration& transform_mode_configuration;
  std::vector<std::unique_ptr<ContiguousCodestreamCode>> ordered_code_ptrs;
  LightFieldTransformMode<PelType>& ref_to_lightfield;

  /**
   * \brief      Checks the consistency of pnt
   *
   * \param[in]  code  The contigous codestream code
   * \param[in]  pnt   The codestream pointer set marker segment (pnt)
   * 
   * Throws if each pointer is not pointing to a SOB marker.
   * \todo throw if the number of entries is different than the number of 4d blocks
   * 
   */
  void check_consistency_of_pnt(const ContiguousCodestreamCode& code,
      const CodestreamPointerSetMarkerSegment& pnt) const {
    auto n_pointers = pnt.get_number_of_pointers();

    for (auto i = decltype(n_pointers){0}; i < n_pointers; ++i) {
      auto index_var = pnt.get_pointer_at(i);
      auto previous_index = uint64_t(0);
      std::visit(
          [&code, &previous_index](auto index) {
            if (index < previous_index) {
              //advancing in the bitstream cannot have a smaller value
              //if this happened it was most probably caused by an overflow
              throw CodestreamPointerSetMarker::OverflowInTheEntriesOfPNT();
            }
            previous_index = index;
            constexpr uint64_t box_lenght_and_type_size = 8;

            if (!((code.get_byte_at(index - box_lenght_and_type_size) ==
                      std::byte{0xFF}) &&
                    (code.get_byte_at(index - box_lenght_and_type_size + 1) ==
                        std::byte{0xA4}))) {
              throw CodestreamPointerSetMarker::
                  CodestreamPointerSetEntryIsNotPointingToSOB(index);
            }
          },
          index_var);
    }
  }


  /**
   * @brief      Gets the number of colour components.
   *
   * @return     The number of colour components.
   */
  virtual uint16_t get_number_of_colour_components() const = 0;
 

 public:
  JPLM4DTransformModeLightFieldCodec(
      const LightfieldDimension<uint32_t>& lightfield_dimension,
      const LightfieldDimension<uint32_t>& block_4d_dimension,
      const JPLMConfiguration& configuration)
      : JPLMLightFieldCodec<PelType>(nullptr),
        lightfield_dimension(lightfield_dimension),
        block_4d_dimension(block_4d_dimension),
        transform_mode_configuration(configuration),
        ref_to_lightfield(static_cast<LightFieldTransformMode<PelType>&>(
            *(this->light_field))) {
    #ifdef BIT_STUFFING_WG1M109068
      std::cerr << "Warning! BIT_STUFFING_WG1M109068 is enabled. The generated bitstreams are not compliant!" << std::endl;
    #endif
  }


  virtual ~JPLM4DTransformModeLightFieldCodec() = default;


  void setup_transform_coefficients(bool forward,
      const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>& max_sizes,
      const std::tuple<double, double, double, double>& scalings);


  void initialize_extension_lengths();


  virtual void finalization(){};


  virtual BorderBlocksPolicy get_border_blocks_policy() const = 0;


  virtual void run() override;


  virtual void run_for_block_4d(const uint32_t channel,
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& size,
      [[maybe_unused]] const uint64_t index) = 0;
};


template<typename PelType>
void JPLM4DTransformModeLightFieldCodec<PelType>::setup_transform_coefficients(
    [[maybe_unused]] bool forward,
    const std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>& max_sizes,
    const std::tuple<double, double, double, double>& scalings) {
  const auto& [t_size, s_size, v_size, u_size] = max_sizes;
  const auto& [t_scaling, s_scaling, v_scaling, u_scaling] = scalings;
  DCT4DCoefficientsManager::get_instance(true).set_transform_max_sizes(
      u_size, v_size, s_size, t_size);

  DCT4DCoefficientsManager::get_instance(true).set_transform_gains(
      u_scaling, v_scaling, s_scaling, t_scaling);

  DCT4DCoefficientsManager::get_instance(false).set_transform_max_sizes(
      u_size, v_size, s_size, t_size);

  DCT4DCoefficientsManager::get_instance(false).set_transform_gains(
      u_scaling, v_scaling, s_scaling, t_scaling);
}


template<typename PelType>
void JPLM4DTransformModeLightFieldCodec<PelType>::run() {
  const auto& block_coordinates_sizes_and_indices = this->ref_to_lightfield.get_block_coordinates_sizes_and_indices(block_4d_dimension);

  const auto& number_of_threads = is_possible_to_paralelize ? transform_mode_configuration.get_number_of_threads() : 1;
  if (is_possible_to_paralelize && transform_mode_configuration.is_verbose()) {
      //todo check if opm is enabled!
      std::cout << "Running in parallel with " << number_of_threads << " threads." << std::endl;
  }

  // std::vector<ProgressCallback> my_callbacks = {make_progress_bar_callback(pbar)};
  const auto& progress_callbacks = transform_mode_configuration.get_callbacks();

  if (progress_callbacks.size() > 0) {
    parallel_for_with_progress(
        block_coordinates_sizes_and_indices, 
        number_of_threads,
        [this](const auto& item) {
            auto&& [position, size, channel, index] = item;
            run_for_block_4d(channel, position, size, index);
        },
        progress_callbacks
    );
  } else {
    parallel_for_with_progress<false>(
      block_coordinates_sizes_and_indices, 
      number_of_threads,
      [this](const auto& item) {
          auto&& [position, size, channel, index] = item;
          run_for_block_4d(channel, position, size, index);
      }
    );
  }

  finalization();

  if (transform_mode_configuration.is_verbose()) {
    std::cout << "DONE" << std::endl;
  }
}


#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_JPLM4DTRANSFORMMODELIGHTFIELDCODEC_H__ */