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

/** \file     JPLM4DTransformModeLightFieldDecoder.h
 *  \brief
 *  \details
 *  \author   Ismael Seidel <i.seidel@samsung.com>
 *  \date     2019-09-09
 */

#ifndef JPLM_LIB_PART2_DECODER_JPLM4DTRANSFORMMODELIGHTFIELDDECODER_H__
#define JPLM_LIB_PART2_DECODER_JPLM4DTRANSFORMMODELIGHTFIELDDECODER_H__

#include <iostream>
#include <tuple>
#include <omp.h>
#include "Lib/Common/Decoder/JPLMDecoderConfiguration.h"
#include "Lib/Common/Boxes/Generic/ContiguousCodestreamCodeInMemory.h"
#include "Lib/Part2/Common/TransformMode/Padding.h"
#include "Lib/Part2/Common/Boxes/JpegPlenoLightFieldBox.h"
#include "Lib/Part2/Common/LightfieldIOConfiguration.h"
#include "Lib/Part2/Common/TransformMode/JPLM4DTransformModeLightFieldCodec.h"
#include "Lib/Part2/Common/TransformMode/LightFieldTransformMode.h"
#include "Lib/Part2/Decoder/JPLMLightFieldDecoder.h"
#include "Lib/Part2/Decoder/TransformMode/CodestreamPointerSetMarkerSegmentParser.h"
#include "Lib/Part2/Decoder/TransformMode/ColourComponentScalingMarkerSegmentParser.h"
#include "Lib/Part2/Decoder/TransformMode/CommonExceptions.h"
#include "Lib/Part2/Decoder/TransformMode/Hierarchical4DDecoder.h"
#include "Lib/Part2/Decoder/TransformMode/LightFieldContigurationMarkerSegmentParser.h"
#include "Lib/Part2/Decoder/TransformMode/PartitionDecoder.h"
#include "Lib/Utils/Stream/BinaryTools.h"
#include "magic_enum.hpp"


template<typename PelType = uint16_t>
class JPLM4DTransformModeLightFieldDecoder
    : public JPLM4DTransformModeLightFieldCodec<PelType>,
      public JPLMLightFieldDecoder<PelType> {
 protected:
  std::shared_ptr<JPLMDecoderConfiguration>
      transform_mode_decoder_configuration;
  std::unique_ptr<LightFieldConfigurationMarkerSegment>
      lightfield_configuration_marker_segment = nullptr;

 private:
  PartitionDecoder partition_decoder; 
  const ContiguousCodestreamCode& codestream_code;
  Hierarchical4DDecoder hierarchical_4d_decoder;

  BorderBlocksPolicy border_blocks_policy = BorderBlocksPolicy::truncate;
  std::optional<CodestreamPointerSetMarkerSegment> codestream_pointer_set_marker_segment;
  std::vector<std::unique_ptr<Hierarchical4DDecoder>> ordered_hierarchical_4d_decoders;

 public:
  JPLM4DTransformModeLightFieldDecoder(
      std::shared_ptr<JPLFile>
          jpl_file,  // ! \todo use this as the JPLCodec file
      const JpegPlenoLightFieldBox& light_field_box,
      const std::string& lightfield_path,
      std::shared_ptr<JPLMDecoderConfiguration> configuration)
      : JPLMLightFieldCodec<PelType>(jpl_file,
            std::make_unique<LightFieldTransformMode<PelType>>(
                LightfieldIOConfiguration(lightfield_path,
                    light_field_box.get_ref_to_contents()
                        .get_ref_to_light_field_header_box()
                        .get_ref_to_contents()
                        .get_ref_to_light_field_header_box()
                        .get_ref_to_contents()
                        .get_light_field_dimension<std::size_t>()),
                light_field_box.get_ref_to_contents()
                    .get_ref_to_light_field_header_box()
                    .get_ref_to_contents()
                    .get_ref_to_light_field_header_box()
                    .get_ref_to_contents()
                    .get_number_of_components(),
                light_field_box.get_ref_to_contents()
                    .get_ref_to_light_field_header_box()
                    .get_ref_to_contents()
                    .get_ref_to_light_field_header_box()
                    .get_ref_to_contents()
                    .get_bits_per_component()),
            *configuration),
        JPLM4DTransformModeLightFieldCodec<PelType>(
            light_field_box.get_ref_to_contents()
                .get_ref_to_light_field_header_box()
                .get_ref_to_contents()
                .get_ref_to_light_field_header_box()
                .get_ref_to_contents()
                .get_light_field_dimension(),
            {9, 9, 64, 64}, //! \todo check the meaning of this value
            *configuration),  //temporary
        JPLMLightFieldDecoder<PelType>(*configuration),
        // light_field_box_(light_field_box),
        transform_mode_decoder_configuration(configuration),
        codestream_code(light_field_box.get_ref_to_contents()
                            .get_ref_to_contiguous_codestream_box()
                            .get_ref_to_contents()
                            .get_ref_to_code()),
        hierarchical_4d_decoder(30, codestream_code) //!\todo correct this!!!!!!
         {
    read_initial_data_from_codestream_code(); 

    //initializes possible extension lengths
    this->ref_to_lightfield.initialize_extension_lengths(this->block_4d_dimension);
    this->ref_to_lightfield.set_border_blocks_policy(get_border_blocks_policy());

    auto& view_io_policy = this->ref_to_lightfield.get_ref_to_view_io_policy();
    view_io_policy.set_save_image_when_release(true)
        .set_overwrite_image_when_save_if_file_already_exists(true);

    // ref_to_lightfield
    
    // if (configuration->get_number_of_threads() > 1) {
    this->is_possible_to_paralelize = check_for_paralellism_capability();
    std::cout << "this->is_possible_to_paralelize = " << this->is_possible_to_paralelize << std::endl;
    // }

    //!\todo remove:
    //std::cout << lightfield_configuration_marker_segment->toString() << std::endl;
    
    
  }


  std::unique_ptr<Hierarchical4DDecoder> get_hierarchical_4d_decoder(const ContiguousCodestreamCode& codestream_code, const uint32_t channel) {
      auto local_hierarchical_4d_decoder =std::make_unique<Hierarchical4DDecoder>(
        lightfield_configuration_marker_segment->get_max_bitplane_at_channel(channel), codestream_code);
      // local_hierarchical_4d_decoder->set_superior_bit_plane(
      //     lightfield_configuration_marker_segment->get_max_bitplane_at_channel(channel)
      // );
      return local_hierarchical_4d_decoder;
  }


  void create_codestream_map_from_pnt_for_parallelization() {

    const auto number_of_ptrs = lightfield_configuration_marker_segment->get_number_of_4d_blocks();

    this->ordered_code_ptrs = std::vector<std::unique_ptr<ContiguousCodestreamCode>>();
    this->ordered_hierarchical_4d_decoders = std::vector<std::unique_ptr<Hierarchical4DDecoder>>();

    // const auto iter = this->get_block_coordinates_and_sizes();
    const auto& offset = uint64_t(8); //-8 ou -16 depending on the Contiguous Codestream Box 
    const auto& pnt = codestream_pointer_set_marker_segment.value();

    std::size_t current_4d_block_index = 0;
    const auto number_of_colour_components = lightfield_configuration_marker_segment->get_number_of_colour_components();
    const auto& ptr0 = pnt.get_pointer_at(0);
    auto begin = std::visit([offset] (const auto& var) {return static_cast<uint64_t>(var-offset);}, ptr0);
    for (auto i = decltype(number_of_ptrs){1}; i <= number_of_ptrs; ++i) {
      auto end = uint64_t{0};
      if (i < number_of_ptrs) {
        const auto& ptr1 = pnt.get_pointer_at(i);
        end = std::visit([offset]   (const auto& var) {return static_cast<uint64_t>(var-offset);}, ptr1);
      } else {
        end = codestream_code.size();
      }
      auto codestream = get_codestream_code_of_4d_block(begin, end);
      this->ordered_code_ptrs.emplace_back(std::move(codestream));
      
      const uint32_t current_channel = current_4d_block_index++ % number_of_colour_components;
      auto local_hierarchical_4d_decoder = get_hierarchical_4d_decoder(*(this->ordered_code_ptrs.back()), current_channel);
      this->ordered_hierarchical_4d_decoders.emplace_back(std::move(local_hierarchical_4d_decoder));
      begin=end;
    }
  }


  void create_codestream_map_from_markers_for_parallelization(const std::vector<std::size_t>& marker_positions) {

    const auto& coordinates_sizes_and_indices = this->ref_to_lightfield.get_block_coordinates_sizes_and_indices(this->block_4d_dimension);

    auto end_vector = std::vector<std::size_t>();
    end_vector.reserve(marker_positions.size());
    for (std::size_t i=1; i< marker_positions.size(); ++i) {
      end_vector.push_back(marker_positions.at(i));
    }
    end_vector.push_back(codestream_code.size());
    assert(end_vector.size() == marker_positions.size());
    assert(end_vector.size() == coordinates_sizes_and_indices.size());

    auto&& zip_iter = iter::zip(marker_positions, end_vector);

    std::size_t current_4d_block_index = 0;
    const auto number_of_colour_components = lightfield_configuration_marker_segment->get_number_of_colour_components();
    for (const auto& [begin, end] : zip_iter) {
      auto codestream = get_codestream_code_of_4d_block(begin, end);
      this->ordered_code_ptrs.emplace_back(std::move(codestream));
      
      const uint32_t current_channel = current_4d_block_index++ % number_of_colour_components;
      auto local_hierarchical_4d_decoder = get_hierarchical_4d_decoder(*(this->ordered_code_ptrs.back()), current_channel);
      this->ordered_hierarchical_4d_decoders.emplace_back(std::move(local_hierarchical_4d_decoder));
    }
  }


  std::unique_ptr<ContiguousCodestreamCode> get_codestream_code_of_4d_block(const std::size_t begin, const std::size_t end) {
    auto codestream = std::make_unique<ContiguousCodestreamCodeInMemory>();
    for (auto b = decltype(begin){begin}; b < end; ++b) {
      codestream->push_byte(codestream_code.get_byte_at(b));
    }
    assert(codestream->get_byte_at(0) == std::byte{0xFF});
    assert(codestream->get_byte_at(1) == std::byte{0xA4});
    assert(codestream->size() == (end - begin));

    codestream->rewind(codestream->size());
    return codestream;
  }


  bool check_for_paralellism_capability() {
    const auto is_verbose = transform_mode_decoder_configuration->is_verbose();
    if (is_verbose) {
      std::cout << "Checking for paralellism capability..." << std::endl;
    }
    if (codestream_pointer_set_marker_segment.has_value()) {
      if (is_verbose) {
        std::cout << "Found a PNT marker segment. Adopting it for parallelism." << std::endl;
      }
      create_codestream_map_from_pnt_for_parallelization();
      return true;
    }

    std::vector<std::size_t> marker_positions;
    const auto& initial_position = codestream_code.get_current_position();
    codestream_code.rewind(2);
    
    while (codestream_code.is_next_valid()) {
      if (codestream_code.peek_next_byte() == std::byte{0xFF}) {
        const auto& marker = get_next_marker(); //possible_marker
      
        if (marker.has_value()) {
          if (marker.value() == Marker::SOB) {
            marker_positions.push_back(codestream_code.get_current_position()-2);
          }
        } 
      } else {
        codestream_code.get_next_byte();
      }
    }

    const auto& number_of_sobs = marker_positions.size();
    const auto& number_of_4d_blocks = lightfield_configuration_marker_segment->get_number_of_4d_blocks();

    if (is_verbose) {
      std::cout << "There are " << number_of_4d_blocks << " 4D blocks in this codestream." << std::endl;
      std::cout << "Found " << number_of_sobs << " possible SOB markers." << std::endl;
    }

    
    if (number_of_4d_blocks == number_of_sobs) {
      //todo support parallelism in this case!
      create_codestream_map_from_markers_for_parallelization(marker_positions);
      return true;
    }

    
    const auto& final_position = 
      codestream_code.get_current_position();
    const auto& delta_position = final_position-initial_position;
    codestream_code.rewind(delta_position);

    const auto number_of_threads = transform_mode_decoder_configuration->get_number_of_threads();

    if (number_of_threads > 1) {
      std::cerr << "WARNING: it is not possible to paralelize the decoding of this file." << std::endl;
      std::cerr << "Althoug parameter --threads is set to " 
                << number_of_threads
                << " , only one thread will be used to decode! " << std::endl;
    }

    return false;
  }


  auto get_next_marker() {
    const auto& bytes = get_next_marker_bytes();
    uint16_t marker_value = (static_cast<uint16_t>(bytes[0]) << 8) + static_cast<uint16_t>(bytes[1]);
    return magic_enum::enum_cast<Marker>(marker_value);
  }


  void read_marker(Marker marker) {
    auto bytes = Markers::get_bytes(marker);
    if (auto byte = codestream_code.get_next_byte(); byte != bytes[0]) {
      throw JPLM4DTransformModeLightFieldDecoderExceptions::
          ExpectingAMarkerException(marker);
    }
    if (auto byte = codestream_code.get_next_byte(); byte != bytes[1]) {
      throw JPLM4DTransformModeLightFieldDecoderExceptions::
          ExpectingAMarkerException(marker);
    }
  }


  std::array<std::byte, 2> get_next_marker_bytes() {
    auto marker = std::array<std::byte, 2>();
    marker[0] = codestream_code.get_next_byte();
    if (marker[0] != std::byte{0xFF}) {
      //throw
    }
    marker[1] = codestream_code.get_next_byte();
    return marker;
  }


  void read_optional_markers_and_marker_segments() {
    auto marker = get_next_marker_bytes(); //if there is no optional marker, reads the first SOB?
    auto bytes_of_scc_marker = Markers::get_bytes(Marker::SCC);
    while (marker[1] == bytes_of_scc_marker[1]) {
      //detected a SCC optional marker
      auto colour_component_scaling_marker_segment =
          ColourComponentScalingMarkerSegmentParser::
              get_colour_component_scaling_marker_segment(codestream_code);
      marker = get_next_marker_bytes();

      auto index_variant =
          colour_component_scaling_marker_segment.get_colour_component_index();
      auto scaling_factor =
          colour_component_scaling_marker_segment.get_scaling_factor();

      std::visit(
          [this, scaling_factor](auto& index) {
            this->partition_decoder.set_colour_component_scaling_factor(
                index, scaling_factor);
            if (transform_mode_decoder_configuration->is_verbose()) {
            std::cout << "Detected scaling factor " << scaling_factor
                      << " for colour channel " << index << ".\n";
                    }
          },
          index_variant);
    }
    auto bytes_of_pnt_marker = Markers::get_bytes(Marker::PNT); 
    if (marker[1] == bytes_of_pnt_marker[1]) {
      codestream_pointer_set_marker_segment =
          CodestreamPointerSetMarkerSegmentParser::
              get_codestream_pointer_set_marker_segment(codestream_code);
      this->check_consistency_of_pnt(
          codestream_code, codestream_pointer_set_marker_segment.value());
      marker = get_next_marker_bytes();
      if (transform_mode_decoder_configuration->is_verbose()) {
        std::cout << "Found a consistent PNT.\n";
      }
    } else {
      if (transform_mode_decoder_configuration->is_verbose()) {
        std::cout
            << "There is no PNT marker segment in the contiguous codestream.\n";
      }
    }
    if (transform_mode_decoder_configuration->is_verbose()) {
      std::cout << "No more optional markers." << std::endl;
    }
  }


  void read_mandatory_markers_and_segment() {
    read_marker(Marker::SOC);
    read_marker(Marker::LFC);
    // LightFieldConfigurationMarkerSegment
    read_light_field_configuration_marker_segment();
  }


  virtual uint16_t get_number_of_colour_components() const override {
    return this->lightfield_configuration_marker_segment
        ->get_number_of_colour_components();
  }


  void read_light_field_configuration_marker_segment() {
    auto lightfield_configuration_marker_segment =
        LightFieldContigurationMarkerSegmentParser::
            get_light_field_configuration_marker_segment(codestream_code);

    //setup the number of channels (NC) in the hierarchical 4d encoder
    partition_decoder.set_number_of_colour_components(
        lightfield_configuration_marker_segment
            .get_number_of_colour_components());


    //gets the superior bit plane value from the LFC marker segment
    auto superior_bit_plane =
        lightfield_configuration_marker_segment.get_max_bitplane_at_channel(0); //\todo check if this 0 is ok!
      
    hierarchical_4d_decoder.set_superior_bit_plane(superior_bit_plane);

    //gets the maximum transform sizes from the LFC marker segment
    const auto& [transform_length_t, transform_length_s, transform_length_v,
                    transform_length_u] =
        lightfield_configuration_marker_segment.get_ref_to_block_dimension()
            .as_tuple();

     this->setup_transform_coefficients(false,
        lightfield_configuration_marker_segment.get_ref_to_block_dimension().as_tuple(),
        {1.0, 1.0, 1.0, 1.0});   ///////


    this->block_4d_dimension =
        lightfield_configuration_marker_segment.get_ref_to_block_dimension();

    const auto& [number_of_vertical_views, number_of_horizontal_views,
                    mNumberOfViewLines, mNumberOfViewColumns] =
        lightfield_configuration_marker_segment
            .get_ref_to_lightfield_dimension();

    switch (lightfield_configuration_marker_segment.get_border_blocks_policy()) {
      case 0:
        border_blocks_policy = BorderBlocksPolicy::padding;
        break;
      case 1:
        border_blocks_policy = BorderBlocksPolicy::truncate;
        break;
      case 2:
        border_blocks_policy = BorderBlocksPolicy::power_of_2_ordered;
        break;
      case 3:
        border_blocks_policy = BorderBlocksPolicy::power_of_2_unordered;
        break;
    }
    PaddingManager::use_order = border_blocks_policy != BorderBlocksPolicy::power_of_2_unordered;
    PaddingManager::enabled = border_blocks_policy == BorderBlocksPolicy::power_of_2_ordered ||
                              border_blocks_policy == BorderBlocksPolicy::power_of_2_unordered;

    if (transform_mode_decoder_configuration->is_verbose()) {
      std::cout << "superior_bit_plane: "
                << static_cast<uint32_t>(superior_bit_plane) << "\n";
      std::cout << "transform_length_t: " << transform_length_t << "\n";
      std::cout << "transform_length_s: " << transform_length_s << "\n";
      std::cout << "transform_length_v: " << transform_length_v << "\n";
      std::cout << "transform_length_u: " << transform_length_u << "\n";
      std::cout << "number_of_vertical_views: " << number_of_vertical_views
                << "\n";
      std::cout << "number_of_horizontal_views: " << number_of_horizontal_views
                << "\n";
      std::cout << "mNumberOfViewLines (v): " << mNumberOfViewLines << "\n";
      std::cout << "mNumberOfViewColumns (u): " << mNumberOfViewColumns << "\n";
      std::cout << "number of colour components: "
                << lightfield_configuration_marker_segment
                       .get_number_of_colour_components()
                << '\n';
      std::cout << "Border policy: "
                << magic_enum::enum_name(this->get_border_blocks_policy())
                << std::endl;
    }

    this->lightfield_configuration_marker_segment =
        std::make_unique<LightFieldConfigurationMarkerSegment>(
            std::move(lightfield_configuration_marker_segment));
  }


  void read_initial_data_from_codestream_code() {
    read_mandatory_markers_and_segment(); //SOC and LFC with marker segment
    read_optional_markers_and_marker_segments(); //SCCs and PNT
  }


  virtual BorderBlocksPolicy get_border_blocks_policy() const override {
    return border_blocks_policy;
  }


  virtual ~JPLM4DTransformModeLightFieldDecoder() = default;


  virtual void finalization() override {
    if (this->transform_mode_decoder_configuration->save_views_when_finalize()) {
      this->ref_to_lightfield.save_views_according_to_view_io_policies();
    }
  }


  Hierarchical4DDecoder& get_reference_to_hierarquical_decoder(const uint64_t index) {
    if (!this->is_possible_to_paralelize) 
      return hierarchical_4d_decoder;
    return *(ordered_hierarchical_4d_decoders[index]);
  }
  

  void clear_hiearchical_decoder(const uint64_t index) {
    if (this->is_possible_to_paralelize) {
      ordered_hierarchical_4d_decoders[index].reset();
    }
  }


  virtual void run_for_block_4d(const uint32_t channel,
      const LightfieldCoordinate<uint32_t>& position,
      const LightfieldDimension<uint32_t>& size, 
      const uint64_t index) override {

    auto& local_hierarchical_4d_decoder = get_reference_to_hierarquical_decoder(index);

    auto local_partition_decoder = PartitionDecoder(partition_decoder);
    
    local_hierarchical_4d_decoder.reset_probability_models();
    
    auto bpp =
        lightfield_configuration_marker_segment->get_max_bitdepth_at_channel(channel);
    
    auto max_channel_value = static_cast<int>(std::pow(2.0, bpp) - 1.0);

    auto decoded_block = local_partition_decoder.decode_partition(
        channel, local_hierarchical_4d_decoder, size);
    
    int level_shift = (max_channel_value + 1) / 2;
    
    decoded_block += level_shift;
    
    decoded_block.clip(0, max_channel_value); // \todo check reduced range colour spaces...
    
    #pragma omp critical 
    {
        this->ref_to_lightfield.set_block_4D_at(decoded_block, channel, position);        
    }

    clear_hiearchical_decoder(index);
    
  }
};


#endif /* end of include guard: JPLM_LIB_PART2_DECODER_JPLM4DTRANSFORMMODELIGHTFIELDDECODER_H__ */
