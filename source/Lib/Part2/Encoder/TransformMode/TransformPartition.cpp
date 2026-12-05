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

/** \file     TransformPartition.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \author   Murilo Bresciani
 *  \date     2024-02-24
 */

#include "TransformPartition.h"


std::unique_ptr<ContiguousCodestreamCode>&& TransformPartition::move_codestream_code_out() {
    return hierarchical_4d_encoder.move_codestream_code_out();
}


void TransformPartition::show_partition_codes() const {
  std::cerr << "Partition code: ";
  for (const auto &flag : partition_code) {
    std::cerr << flag;
  }
  std::cerr << '\n';
}


/*! Evaluates the Lagrangian cost of the optimum multiscale transform for the input block as well as the transformed block */
RDCostResult TransformPartition::rd_optimize_transform(const Block4D &input_block) {
  partition_code.clear();

  //copies the current hierarchical_4d_encoder arithmetic model to the optimizer model.
  hierarchical_4d_encoder.load_optimizer_state();

  mPartitionData = std::make_unique<Block4D>(input_block.length);

  auto rd_cost = rd_optimize_transform(
                    input_block, *mPartitionData, 
                    base_case_partitioner,
                    partition_code);

  hierarchical_4d_encoder.load_optimizer_state();

  return rd_cost;
}


void update_partition_code(std::vector<PartitionFlag>& partition_code, const std::vector<PartitionFlag>& other) {
    partition_code.reserve(partition_code.size() + other.size());
    partition_code.insert(partition_code.end(),other.begin(), other.end());
}


RDCostResult TransformPartition::rd_optimize_transform(const Block4D &input_block,
    Block4D &transformed_block, const Partitioner<int, uint32_t> &partitioner,
    std::vector<PartitionFlag> &partition_code) {

  /*! returns the Lagrangian cost of one step of the optimization of the multiscale transform for the input
   * block as well as the transformed block */
  
  //saves the current hierarchical_4d_encoder arithmetic model to initial_model.
  auto initial_model = hierarchical_4d_encoder.get_optimization_model();

  //copy the input_block to block_0 and apply transform
  auto block_0 = Block4D(input_block, partitioner.get_lenghts(), partitioner.get_position());

  auto dctblock = DCT4DBlock(block_0, scaling_factor_for_colour_component, fixed_point_fractional_bits);
  auto error_scaling_factor = scaling_factor_for_colour_component * scaling_factor_for_colour_component * dctblock.get_coefficients_mult();
  
  // dctblock.swap_data_with_block(block_0);

  //copy the transformed input block to hierarchical_4d_encoder.block
  hierarchical_4d_encoder.block = std::make_unique<Block4D>(dctblock.length, dctblock.mPixelData);  //copy, its not possible to move...

  
  if (!hierarchical_4d_encoder.has_optimal_bit_plane()) {
    hierarchical_4d_encoder.find_and_set_optimum_bit_plane(scaled_lambda);
  }

  //initializing the best cost as the cost of not partitioning
  auto best_rd_cost = RDCostResult(scaled_lambda, 0, 1.0, 0);
  //call rd_optimize_hexadecatree method from hierarchical_4d_encoder to evaluate J0
  const auto& [rd_cost, _] =
      hierarchical_4d_encoder.rd_optimize_hexadecatree({0, 0, 0, 0},
         hierarchical_4d_encoder.block->get_dimension(),
          scaled_lambda, hierarchical_4d_encoder.get_superior_bit_plane());

  best_rd_cost+=rd_cost;
  best_rd_cost.set_distortion((best_rd_cost.get_distortion()) / (error_scaling_factor));

  auto best_partition_modes = std::vector{PartitionFlag::transform};

  //Saves the current optimization model as the best one
  auto best_model = hierarchical_4d_encoder.get_optimization_model();
  auto best_partitioned_block = static_cast<Block4D>(std::move(dctblock));

  evaluate_split_for_partitions<PartitionFlag::spatialSplit, PartitionFlag::viewSplit>(
    input_block, partitioner, 
    initial_model,
    best_rd_cost,
    best_partition_modes, best_model, best_partitioned_block
  );

  hierarchical_4d_encoder.set_optimization_model(best_model);
  transformed_block = std::move(best_partitioned_block);
  update_partition_code(partition_code, best_partition_modes);

  return best_rd_cost;
}


RDCostResult TransformPartition::encode_partition() {
  hierarchical_4d_encoder.write_sob_marker();
  hierarchical_4d_encoder.encode_inferior_bit_plane_value();

  int partition_flag_index = 0;
  return encode_partition(base_case_partitioner, partition_flag_index);
}


RDCostResult TransformPartition::encode_partition(
    const Partitioner<int, uint32_t> &partitioner, int& partition_flag_index) {
        
  switch (partition_code[partition_flag_index++]) {
    case PartitionFlag::transform: {
      return encode<PartitionFlag::transform>(partitioner, partition_flag_index);
    }
    case PartitionFlag::spatialSplit: {
        return encode<PartitionFlag::spatialSplit>(partitioner, partition_flag_index);
    }
    case PartitionFlag::viewSplit: {
        return encode<PartitionFlag::viewSplit>(partitioner, partition_flag_index);
    }
  }
  throw JPLM4DTransformModeLightFieldEncoderExceptions::InvalidPartitionCode();
}
