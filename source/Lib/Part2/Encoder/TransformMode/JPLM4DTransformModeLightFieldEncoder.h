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

/** \file     JPLM4DTransformModeLightFieldEncoder.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2024-03-20
 */

#ifndef JPLM_LIB_PART2_ENCODER_JPLM4DTRANSFORMMODELIGHTFIELDENCODER_H__
#define JPLM_LIB_PART2_ENCODER_JPLM4DTRANSFORMMODELIGHTFIELDENCODER_H__

#include <string>
#include <unordered_map>
#include <omp.h>

#include "Lib/Common/Boxes/Generic/ContiguousCodestreamCode.h"

//adopting pragmas to get rid of CPP Console Table warnings during compilation
#pragma GCC diagnostic push 

#include "CppConsoleTable/CppConsoleTable.hpp"

#pragma GCC diagnostic ignored "-Wunused-but-set-variable"

#pragma GCC diagnostic pop

#include "Lib/Part2/Common/TransformMode/BorderBlocksPolicy.h"
#include "Lib/Part2/Common/TransformMode/Padding.h"
#include "Lib/Part2/Common/TransformMode/JPLM4DTransformModeLightFieldCodec.h"
#include "Lib/Part2/Common/TransformMode/LightFieldConfigurationMarkerSegment.h"
#include "Lib/Part2/Common/TransformMode/ColourComponentScalingMarkerSegment.h"

#include "Lib/Part2/Encoder/JPLMLightFieldEncoder.h"
#include "Lib/Part2/Encoder/TransformMode/JPLMEncoderConfigurationLightField4DTransformMode.h"
#include "Lib/Part2/Encoder/TransformMode/TransformPartition.h"
#include "Lib/Part2/Encoder/TransformMode/Report4DTransformMode.h"


template<typename PelType = uint16_t>
class JPLM4DTransformModeLightFieldEncoder
    : public JPLM4DTransformModeLightFieldCodec<PelType>,
      public JPLMLightFieldEncoder<PelType> {
 protected:
  std::shared_ptr<JPLMEncoderConfigurationLightField4DTransformMode>
      transform_mode_encoder_configuration;
  LightFieldConfigurationMarkerSegment lightfield_configuration_marker_segment;
  std::vector<ColourComponentScalingMarkerSegment> sccs;
  
  Report4DTransformMode reporter;

  virtual uint16_t get_number_of_colour_components() const override {
    return transform_mode_encoder_configuration
        ->get_number_of_colour_channels();
  }


  template<typename type_of_pnt_entry>
  std::size_t get_size_of_pnt() const {
    //here needs to sum 12 instead of 9 because it accounts for the marker and SLmar
    //12: 2 (PNT) + 1 (SLpnt) + 8 (Lpnt) + 1 (Spnt)
    return 12 +
           (lightfield_configuration_marker_segment.get_number_of_4d_blocks() *
               sizeof(type_of_pnt_entry));
  }

  // NOTE 2
  // The PPnt pointer indicates the position of the addressed 4D block codestream 
  // – its SOB marker – in the Contiguous Codestream box 
  // counting from the beginning of this box, i.e. the LBox field.
  uint64_t offset_from_LBox_field_from_contigous_codestream_box_until_first_sob(
              uint64_t bytes_in_codestream_including_all_markers,
              uint64_t total_bytes_in_codestream) const noexcept {


    //begins with 8, which is the size of LBox and TBox, assuming that XLBox is not used.
    auto n_bytes = uint64_t(8)+bytes_in_codestream_including_all_markers;
    if (n_bytes > std::numeric_limits<uint32_t>::max()) {
      //codestream_box_will_use_XLBox_field
      //thus 8 bytes more are needed
      n_bytes+=uint64_t(8);
    }
    //return n_bytes removing the total_bytes_in_codestream because
    //we are getting the offset
    return n_bytes-total_bytes_in_codestream;
  }


  template<typename type_of_pnt_entry>
  uint64_t get_offset_from_box_header_and_pnt_assuming_ppnt_of_type(
                          uint64_t total_bytes_in_codestream,
                          uint64_t size_of_mandatory_markers_before_pnt, 
                          uint64_t size_of_scc_markers) const noexcept {
    auto bytes_in_codestream_including_all_markers = 
                                    total_bytes_in_codestream
                                  + size_of_mandatory_markers_before_pnt
                                  + size_of_scc_markers
                                  + get_size_of_pnt<type_of_pnt_entry>();
    return offset_from_LBox_field_from_contigous_codestream_box_until_first_sob(
      bytes_in_codestream_including_all_markers, total_bytes_in_codestream
    );
  }


  //make it protected
  std::unique_ptr<ContiguousCodestreamCodeInMemory> initialize_contiguous_codestream_code_with_mandatory_markers() const {
    auto codestream_code = std::make_unique<ContiguousCodestreamCodeInMemory>();    
    
    codestream_code->push_bytes(Markers::get_bytes(Marker::SOC));
    codestream_code->push_bytes(lightfield_configuration_marker_segment.get_bytes());

    //adds the size as it points to the first byte of the SOB marker
    //the cast is to ensure the variant will contain only uint64_t at first
    //thus avoinding possible overflow with uint32_T
    // byte_index_for_pnt.push_back(static_cast<uint64_t>(
    //     number_of_bytes_in_codestream_before_encoding_block));
    
    
    // if (pnt) {
    //   codestream_code->insert_bytes(first_sob_position, pnt->get_bytes());
    // }
    return codestream_code;
  }


  void initialize_scc() {
    const auto& number_of_colour_components = this->get_number_of_colour_components();
    sccs = std::vector<ColourComponentScalingMarkerSegment>();
    sccs.reserve(number_of_colour_components);
    for (auto i = decltype(number_of_colour_components){0}; i < number_of_colour_components; ++i) {
      const auto desired_scaling_factor = this->transform_mode_encoder_configuration->get_scaling_factor_for_colour_component(i);
      const auto& scc = ColourComponentScalingMarkerSegment(number_of_colour_components, i, desired_scaling_factor);
      // std::cout << scc.get_scaling_factor() << std::endl;
      const auto actual_scaling_factor = scc.get_scaling_factor();
      if (actual_scaling_factor != desired_scaling_factor) {
        std::cout << "WARNING! Desired scaling factor for colour component " << i << " was " << desired_scaling_factor
        << ". However, the encoder will use " << actual_scaling_factor << " because the representation capability of the "
        << "SCC marker." << std::endl;
      }
      sccs.push_back(scc);
    }
  }


  std::unique_ptr<ContiguousCodestreamCode> get_scc_marker_segments() const {
    auto scc_marker_segments = std::make_unique<ContiguousCodestreamCodeInMemory>();  
    
    const auto& number_of_colour_components = this->get_number_of_colour_components();
    for (auto i = decltype(number_of_colour_components){0}; i < number_of_colour_components; ++i) {
      const auto& scc = sccs[i];
      if (scc.get_scaling_factor() != 1.0) {
        scc_marker_segments->push_bytes(scc.get_bytes());
      }
    }

    if (scc_marker_segments->size() > 0) {
      return scc_marker_segments;
    }
      
    return nullptr;
  }


  std::unique_ptr<ContiguousCodestreamCode> get_pnt_marker_segment(
                              uint64_t size_of_scc_markers) const {

    if (!transform_mode_encoder_configuration
             ->insert_codestream_pointer_set() 
        && 
        !transform_mode_encoder_configuration
             ->auto_codestream_pointer_set()) {
      return nullptr;
    }
    if (transform_mode_encoder_configuration->is_verbose()) {
      if (transform_mode_encoder_configuration->insert_codestream_pointer_set()) {
        std::cout << "PNT enabled" << std::endl;
      }
      if (transform_mode_encoder_configuration->auto_codestream_pointer_set()) {
        std::cout << "Auto PNT enabled" << std::endl;
      }
    }

    uint64_t total_bytes = 0;
    
    const auto iter = this->ref_to_lightfield.get_block_coordinates_sizes_and_indices(this->block_4d_dimension);
    std::vector<uint64_t> ordered_positions; //list of positions of each sob w.r.t 0
    ordered_positions.reserve(iter.size());


    if (transform_mode_encoder_configuration->auto_codestream_pointer_set()) {
      size_t number_of_sobs = 0;
      for (const std::unique_ptr<ContiguousCodestreamCode>& codestream_of_4d_block: this->ordered_code_ptrs) {
        codestream_of_4d_block->rewind();
        while (codestream_of_4d_block->is_next_valid()) {
          if (codestream_of_4d_block->peek_next_byte() == std::byte{0xFF}) {
            auto bytes = std::array<std::byte, 2>();
            bytes[0] = codestream_of_4d_block->get_next_byte();
            assert(bytes[0] == std::byte{0xFF});
            bytes[1] = codestream_of_4d_block->get_next_byte();
            uint16_t marker_value = (static_cast<uint16_t>(bytes[0]) << 8) + static_cast<uint16_t>(bytes[1]);
            const auto& marker = magic_enum::enum_cast<Marker>(marker_value); //possible_marker
            if (marker.has_value() && marker.value() == Marker::SOB) {
                ++number_of_sobs;
            }
          } else {
            codestream_of_4d_block->get_next_byte();
          }
        }
        //\todo the code bellow is equal to the for in else. refactor this...
        ordered_positions.emplace_back(total_bytes);
        total_bytes+=codestream_of_4d_block->size();
      }
      //\todo: refactor the verbose messages...
      const auto& number_of_4d_blocks = lightfield_configuration_marker_segment.get_number_of_4d_blocks();
      if (number_of_4d_blocks == number_of_sobs) {
        if (transform_mode_encoder_configuration->is_verbose()) {
          std::cout << "Auto PNT enabled. No need for including PNT" << std::endl;
          std::cout << "N_4D (" << number_of_4d_blocks << ") == N_SOB (" << number_of_sobs << ")" << std::endl;
        }
        return nullptr;
      }
      if (transform_mode_encoder_configuration->is_verbose()) {
          std::cout << "Auto PNT enabled. PNT will be included..." << std::endl;
          std::cout << "N_4D (" << number_of_4d_blocks << ") != N_SOB (" << number_of_sobs << ")" << std::endl;
      }
    } else {
      for (const auto& codestream_of_4d_block: this->ordered_code_ptrs) {
        ordered_positions.emplace_back(total_bytes);
        total_bytes+=codestream_of_4d_block->size();
      }
    }
    
    const uint64_t size_of_mandatory_markers_before_pnt = 52; //\todo: document this magic number

    if (transform_mode_encoder_configuration->is_verbose()) {
      std::cout << "Total bytes: " << total_bytes << std::endl;
    }

    //position w.r.t the first SOB
    const uint64_t position_of_last_sob = ordered_positions.back();

    const auto& offset_until_first_sob_assuming_ppnt_as_uint32_t = 
          get_offset_from_box_header_and_pnt_assuming_ppnt_of_type<uint32_t>(
                                            total_bytes,
                                            size_of_mandatory_markers_before_pnt, 
                                            size_of_scc_markers
                                          );

    const uint64_t last_ppnt_assuming_uint32_t = position_of_last_sob
                              + offset_until_first_sob_assuming_ppnt_as_uint32_t;

    
    
    if (transform_mode_encoder_configuration->is_verbose()) {
      std::cout << position_of_last_sob << std::endl;
      std::cout << last_ppnt_assuming_uint32_t << std::endl;
    }

    std::vector<std::variant<uint32_t, uint64_t>> byte_index_for_pnt;
    byte_index_for_pnt.reserve(
        lightfield_configuration_marker_segment.get_number_of_4d_blocks());

    // byte_index_for_pnt.push_back(static_cast<uint64_t>(number_of_bytes_in_codestream_before_encoding_block));

    if (last_ppnt_assuming_uint32_t > std::numeric_limits<uint32_t>::max()) {
      const auto& offset_until_first_sob_with_ppnt_as_uint64_t = 
          get_offset_from_box_header_and_pnt_assuming_ppnt_of_type<uint64_t>(
                                            total_bytes,
                                            size_of_mandatory_markers_before_pnt, 
                                            size_of_scc_markers
                                          );

      for (const auto& sob_position_wrt_0: ordered_positions) {
        byte_index_for_pnt.emplace_back(static_cast<uint64_t>(sob_position_wrt_0+offset_until_first_sob_with_ppnt_as_uint64_t));
      }
    } else { // pnt can have ppnt's with 32 bits
      for (const auto& sob_position_wrt_0: ordered_positions) {
        byte_index_for_pnt.emplace_back(static_cast<uint32_t>(sob_position_wrt_0+offset_until_first_sob_assuming_ppnt_as_uint32_t));
      }
       
      assert(std::visit([] (const auto& var) {return static_cast<uint64_t>(var);}, byte_index_for_pnt.back()) == last_ppnt_assuming_uint32_t);
    }

    assert(byte_index_for_pnt.size() == lightfield_configuration_marker_segment.get_number_of_4d_blocks());

    auto pnt_marker_segment = std::make_unique<CodestreamPointerSetMarkerSegment>(byte_index_for_pnt);
    if (pnt_marker_segment) {
      auto pnt_marker_segment_codestream = std::make_unique<ContiguousCodestreamCodeInMemory>();
      pnt_marker_segment_codestream->push_bytes(pnt_marker_segment->get_bytes());
      return pnt_marker_segment_codestream;
    } 

    //\todo throw error  
    std::cerr << "error" << std::endl;
  
    return nullptr;
  }


  std::unique_ptr<ContiguousCodestreamCode> initialize_optional_marker_segments() const {
    
    auto optional_marker_segments_codestream_code = std::make_unique<ContiguousCodestreamCodeInMemory>();
    assert(optional_marker_segments_codestream_code->size() == 0);

    const auto& scc_marker_segments_codestream = get_scc_marker_segments();
    if (scc_marker_segments_codestream) {
      optional_marker_segments_codestream_code->merge(*scc_marker_segments_codestream);
      assert(optional_marker_segments_codestream_code->size() == scc_marker_segments_codestream->size());
    }

    //PNT
    const auto& pnt_marker_segment_codestream = get_pnt_marker_segment(optional_marker_segments_codestream_code->size());
    if (pnt_marker_segment_codestream) {
      optional_marker_segments_codestream_code->merge(*pnt_marker_segment_codestream);
    }
    return optional_marker_segments_codestream_code;

  }


  //\todo check if it is possible to make it const
  std::unique_ptr<ContiguousCodestreamBox> get_contiguous_codestream_box() {
    

    auto codestream_code = initialize_contiguous_codestream_code_with_mandatory_markers();
    auto optional_marker_segments_codestream_code = initialize_optional_marker_segments();

    codestream_code->merge(*optional_marker_segments_codestream_code);
    if (transform_mode_encoder_configuration->is_verbose()) {
      std::cout << "Size of codestream code with SOC and LFC " 
                << codestream_code->size()
                << std::endl;
    
      //todo add assert here for the size of codestream code;
      std::cout << lightfield_configuration_marker_segment.get_length_of_marker_segment() << std::endl;
      // SOC has 2 btes
      // LFC has 42+2*NC+2 (50?)
      //add SCC???
    }
    
    for (auto& unique_ptr_to_codestream_code: this->ordered_code_ptrs) {
      codestream_code->merge(std::move(*unique_ptr_to_codestream_code));
    }

    auto eoc_bytes = Markers::get_bytes(Marker::EOC);
    codestream_code->push_byte(eoc_bytes[0]);
    codestream_code->push_byte(eoc_bytes[1]);

    auto contents = std::make_unique<ContiguousCodestreamContents>(
        std::move(codestream_code));
    auto contigous_codestream_box =
        std::make_unique<ContiguousCodestreamBox>(std::move(contents));
    return contigous_codestream_box;
  }


  void check_lightfield_size() const {
    const auto& size_from_configuration = this->
        transform_mode_encoder_configuration->
        get_lightfield_io_configurations().get_size();
    const auto& size_from_files = this->light_field->get_dimensions();
    if (size_from_configuration != size_from_files) {
      throw JPLM4DTransformModeLightFieldEncoderExceptions::
        DimensionFromConfigurationDoesNotMatchFilesException(
          size_from_configuration,
          size_from_files);
    }
  }


 public:
  JPLM4DTransformModeLightFieldEncoder(
      std::shared_ptr<JPLMEncoderConfigurationLightField4DTransformMode>
          configuration)
      : JPLMLightFieldCodec<PelType>(
            std::make_unique<LightFieldTransformMode<PelType>>(
                configuration->get_lightfield_io_configurations()),
            *configuration),
        JPLM4DTransformModeLightFieldCodec<PelType>(
            {configuration->get_lightfield_io_configurations().get_size()},
            {configuration->get_maximal_transform_sizes()}, *configuration),
        JPLMLightFieldEncoder<PelType>(*configuration),
        transform_mode_encoder_configuration(configuration),
        lightfield_configuration_marker_segment(
            {transform_mode_encoder_configuration
                    ->get_lightfield_io_configurations()
                    .get_size()},  //lightfield_dimension,
            transform_mode_encoder_configuration->get_bitdepths(),  //Ssiz
            {transform_mode_encoder_configuration
                    ->get_maximal_transform_sizes()},  //block_dimension,
            transform_mode_encoder_configuration->get_max_bitplanes(),  //max_bitplane
            uint8_t(transform_mode_encoder_configuration->get_border_blocks_policy()),
            !transform_mode_encoder_configuration->get_forced_max_bitplanes()// compute max bitplane
            ),
        reporter(
          *configuration,
          this->light_field->get_number_of_channels_in_view(),
          this->light_field->get_total_number_of_pixels_per_channel(),
          lightfield_configuration_marker_segment.get_number_of_4d_blocks(),
          this->light_field->get_views_bpp()
        ) {

    check_lightfield_size();

    this->setup_transform_coefficients(true,
        transform_mode_encoder_configuration->get_maximal_transform_sizes(),
        transform_mode_encoder_configuration->get_transform_scalings());

    this->ref_to_lightfield.initialize_extension_lengths(this->block_4d_dimension);
    this->ref_to_lightfield.set_border_blocks_policy(get_border_blocks_policy());
    PaddingManager::use_order = get_border_blocks_policy() != BorderBlocksPolicy::power_of_2_unordered;
    PaddingManager::use_composite = transform_mode_encoder_configuration->get_composite_padding();
    PaddingManager::enabled = get_border_blocks_policy() == BorderBlocksPolicy::power_of_2_ordered ||
                              get_border_blocks_policy() == BorderBlocksPolicy::power_of_2_unordered;

    this->initialize_scc();

    //the encoder is always possible to paralelize
    this->is_possible_to_paralelize = true;

    const auto& number_of_4d_blocks = lightfield_configuration_marker_segment.get_number_of_4d_blocks();
    this->ordered_code_ptrs = std::vector<std::unique_ptr<ContiguousCodestreamCode>>(number_of_4d_blocks);
  }


  bool is_truncated() {
    return transform_mode_encoder_configuration->get_border_blocks_policy() ==
           BorderBlocksPolicy::truncate;
  }


  virtual BorderBlocksPolicy get_border_blocks_policy() const override {
    return transform_mode_encoder_configuration->get_border_blocks_policy();
  }


  void finalization() override;


  virtual ~JPLM4DTransformModeLightFieldEncoder() = default;


  void run_for_block_4d(const uint32_t channel,
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& size,
      [[maybe_unused]] const uint64_t index) override;


  void show_error_estimate();
};


template<typename PelType>
void JPLM4DTransformModeLightFieldEncoder<PelType>::show_error_estimate() {

  reporter.set_jpl_file_size(this->jpl_file->size());
  reporter.update_report();

  if (transform_mode_encoder_configuration->show_error_estimate()) {
    auto terminal_report = Report4DTransformModeTerminal();
    terminal_report.show_report(this->reporter);
  }
    
  auto json_report = Report4DTransformModeJson();
  json_report.show_report(this->reporter);

  if (!is_truncated()) {
    std::cerr
        << "WARNING: the error estimates are considering errors outside the "
            "lightfield as the block dimensions are not truncated. "
        << '\n';
    std::cerr << "\n###############################################\n\n";
  }
}


template<typename PelType>
void JPLM4DTransformModeLightFieldEncoder<PelType>::finalization() {
  auto& codestreams = this->jpl_file->get_reference_to_codestreams();
  
  //todo check to add to codestreams different than 0!
  auto& first_codestream = *(codestreams.at(0));
  
  auto& first_codestream_as_part2 =
      static_cast<JpegPlenoLightFieldBox&>(first_codestream);
  auto& lightfield_box_contents =
      first_codestream_as_part2.get_ref_to_contents();
  auto codestream_box = get_contiguous_codestream_box();
  lightfield_box_contents.add_contiguous_codestream_box(
      std::move(codestream_box));

  this->show_error_estimate();
}


template<typename PelType>
void JPLM4DTransformModeLightFieldEncoder<PelType>::run_for_block_4d(
    const uint32_t channel, const LightfieldCoordinate<uint32_t>& position,
    const LightfieldDimension<uint32_t>& size, [[maybe_unused]] const uint64_t index) {


    int level_shift = -std::pow(2.0, this->ref_to_lightfield.get_views_bpp() - 1); 
    //obtaining the block_4d data from the light field
    // the get_block_4D_from method has a critical section to avoid thread conflicts
    auto block_4d = this->ref_to_lightfield.get_block_4D_from(channel, position, size);

    //make all data in the interval centered at 0 (e.g., [0-255] -> [-128, 127])
    block_4d += level_shift;

    auto transform_partition = TransformPartition(*transform_mode_encoder_configuration, 
                                                  size,
                                                  lightfield_configuration_marker_segment.get_max_bitplane_at_channel(channel),
                                                  sccs[channel].get_scaling_factor());


  //! \todo check what happens to the metrics for shrink = 0;
  const auto& rd_cost = transform_partition.rd_optimize_transform(block_4d);
  transform_partition.encode_partition();
  
  if (transform_mode_encoder_configuration->is_verbose()) {
    #pragma omp critical
    {
      transform_partition.show_partition_codes();
      transform_partition.show_inferior_bit_plane();
    }
  }

  this->ordered_code_ptrs[index] = std::move(transform_partition.move_codestream_code_out());
  reporter.add_rd_cost({channel, this->ordered_code_ptrs[index]->size(), rd_cost.get_distortion()}, index);

}

#endif /* end of include guard: JPLM_LIB_PART2_ENCODER_JPLM4DTRANSFORMMODELIGHTFIELDENCODER_H__ */