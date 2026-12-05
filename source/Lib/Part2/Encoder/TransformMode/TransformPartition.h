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

/** \file     TransformPartition.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Murilo Bresciani
 *  \date     2024-02-25
 */

#ifndef JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_TRANSFORMPARTITION_H__
#define JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_TRANSFORMPARTITION_H__



#include "Lib/Part2/Common/TransformMode/DCT4DBlock.h"

#include "Lib/Part2/Encoder/TransformMode/JPLMEncoderConfigurationLightField4DTransformMode.h"
#include "Lib/Part2/Encoder/TransformMode/CommonExceptions.h"
#include "Lib/Part2/Encoder/TransformMode/Hierarchical4DEncoder.h"
#include "Lib/Part2/Common/TransformMode/Partitioner.h"


class TransformPartition {
 private:
  Hierarchical4DEncoder hierarchical_4d_encoder;
  const LightfieldDimension<uint32_t> minimum_transform_lengths;
  const Partitioner<int, uint32_t> base_case_partitioner;
  const double lambda;
  const double scaled_lambda;
  const double scaling_factor_for_colour_component;
  const int fixed_point_fractional_bits;

  std::vector<PartitionFlag> partition_code;

  //Optimization
  RDCostResult rd_optimize_transform(const Block4D &inputBlock,
      Block4D &transformedBlock, const Partitioner<int, uint32_t> &partitioner, 
      std::vector<PartitionFlag> &partition_code);


  template<PartitionFlag partition_type>
  void evaluate_split(
                const Block4D& input_block,
                const Partitioner<int, uint32_t>& partitioner,
                const ProbabilityModelsHandler& probability_model,
                RDCostResult& best_rd_cost,
                std::vector<PartitionFlag>& best_partition_modes,
                ProbabilityModelsHandler& best_model,
                Block4D& best_partitioned_block) {

    static_assert(partition_type != PartitionFlag::transform,
      "This method should not be used for transform type partition.");

    if (!partitioner.is_possible_to_split<partition_type>()) {
        return;
    } 

    auto partition_flags = std::vector{partition_type};
    hierarchical_4d_encoder.set_optimization_model(probability_model);
    
    std::array<std::vector<PartitionFlag>,4> partition_modes;
    std::array<std::unique_ptr<Block4D>, 4> transformed_blocks;
    auto rd_cost_of_split = RDCostResult(2.0 * scaled_lambda,0,2.0,0);
    
    const auto& partition_partitioners = partitioner.get_partitioners_for_splits<partition_type>();
    
    for (int i = 0; i<4; ++i) {
      transformed_blocks[i] = std::make_unique<Block4D>(partition_partitioners[i].get_lenghts());
      rd_cost_of_split +=
      rd_optimize_transform(input_block, *transformed_blocks[i], 
          partition_partitioners[i], 
          partition_modes[i]);
          //early-termination
          if (rd_cost_of_split >= best_rd_cost) {
              return;
          }
    }
    
    if (rd_cost_of_split < best_rd_cost) {
      for (const auto& partition_mode: partition_modes) {
        partition_flags.insert(partition_flags.end(), partition_mode.begin(), partition_mode.end());
      }

      const auto& offsets = partitioner.get_offsets<partition_type>();

      Block4D transformed_block(partitioner.get_lenghts());
      for (int i =0; i<4;++i) {
          transformed_block.copy_sub_block_from(*transformed_blocks[i], {0,0,0,0}, offsets[i]);
      }

      best_partition_modes = std::move(partition_flags);
      best_model = hierarchical_4d_encoder.get_optimization_model();
      best_partitioned_block = std::move(transformed_block);
      best_rd_cost = std::move(rd_cost_of_split);
    }
  }


  template <PartitionFlag... flags>
  void evaluate_split_for_partitions(const Block4D& input_block,
                  const Partitioner<int, uint32_t>& partitioner,
                  const ProbabilityModelsHandler& probability_model,
                  RDCostResult& best_rd_cost,
                  std::vector<PartitionFlag>& best_partition_modes,
                  ProbabilityModelsHandler& best_model,
                  Block4D& best_partitioned_block) {
      (evaluate_split<flags>(
          input_block,
          partitioner,
          probability_model,
          best_rd_cost,
          best_partition_modes,
          best_model,
          best_partitioned_block
      ), ...);
  }

  
  //Encoding
  template<PartitionFlag partition_flag>
  RDCostResult encode(const Partitioner<int, uint32_t> &partitioner, int& partition_flag_index) {
      if constexpr (partition_flag == PartitionFlag::transform) {
          hierarchical_4d_encoder.encode_partition_flag<partition_flag>();
          //\todo check why the following code causes seg fault
          //possibly because it copies onto itself
          // hierarchical_4d_encoder.block = Block4D(hierarchical_4d_encoder.block, lengths, position);
          hierarchical_4d_encoder.block->set_length(partitioner.get_lenghts());
          hierarchical_4d_encoder.block->copy_sub_block_from(*mPartitionData, partitioner.get_position());
          return hierarchical_4d_encoder.encode_sub_block(scaled_lambda);
      } else {
        const auto& partitioners = partitioner.get_partitioners_for_splits<partition_flag>();
        hierarchical_4d_encoder.encode_partition_flag<partition_flag>();
        auto rd_cost = RDCostResult(0,0,0,0);
        for (int i =0; i<4; ++i) { //encodes the four partitions
          rd_cost+=encode_partition(partitioners[i], partition_flag_index);
        }
        return rd_cost;
      }
  }


  RDCostResult encode_partition(
      const Partitioner<int, uint32_t> &partitioner, int& partition_flag_index);

  /*!< DCT of all subblocks of the partition.
  Data is included in this block during partition optimization */
  std::unique_ptr<Block4D> mPartitionData; 
  // Block4D mPartitionData;


public:

  TransformPartition( const JPLMEncoderConfigurationLightField4DTransformMode& configuration,
                      const LightfieldDimension<uint32_t> block_size, //needed because of the truncate case...
                      const uint8_t max_bitplane,
                      const double scaling_factor_for_colour_component) 
  : hierarchical_4d_encoder(Hierarchical4DEncoder{max_bitplane, configuration.get_maximal_transform_dimension().get_u()}),
    minimum_transform_lengths(configuration.get_minimal_transform_dimension()),
    base_case_partitioner({LightfieldCoordinate<int>{0, 0, 0, 0}, block_size, minimum_transform_lengths}),
    lambda(configuration.get_lambda()),
    scaled_lambda(lambda * configuration.get_maximal_transform_dimension().get_number_of_pixels_per_lightfield()),
    scaling_factor_for_colour_component(scaling_factor_for_colour_component),
    fixed_point_fractional_bits(configuration.get_fixed_point_fractional_bits()) {
  }


  void show_inferior_bit_plane() const {
      hierarchical_4d_encoder.show_inferior_bit_plane();
  }


  ~TransformPartition() = default;


  RDCostResult rd_optimize_transform(const Block4D &inputBlock);


  RDCostResult encode_partition();


  void show_partition_codes() const;


  std::unique_ptr<ContiguousCodestreamCode>&& move_codestream_code_out();
};

#endif /* end of include guard: JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_TRANSFORMPARTITION_H__ */