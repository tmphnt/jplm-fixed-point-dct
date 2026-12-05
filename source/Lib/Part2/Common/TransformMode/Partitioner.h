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

/** \file     Partitioner.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-02-25
 */

#ifndef JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_PARTITIONER_H__
#define JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_PARTITIONER_H__

//think about a better name
// perhaps it will be possible to also hold the 4D block
// Block4DPartitioner as a wrapper?

#include "Lib/Part2/Common/TransformMode/PartitionFlag.h"
#include "Lib/Part2/Common/TransformMode/DCT4DBlock.h"

template<typename T0, typename T1>
class Partitioner
{
private:
  const LightfieldCoordinate<T0> my_position;
  const LightfieldDimension<T1> my_lenghts;
  const LightfieldDimension<T1> minimum_partition_dimension;




  auto get_offsets_spatial_split() const {
    auto offsets = std::array {
                std::make_tuple(std::size_t(0),std::size_t(0),std::size_t(0),std::size_t(0)),
                std::make_tuple(std::size_t(0),std::size_t(0),std::size_t(0),std::size_t(my_lenghts.get_u()/2)),
                std::make_tuple(std::size_t(0),std::size_t(0),std::size_t(my_lenghts.get_v()/2),std::size_t(my_lenghts.get_u()/2)),
                std::make_tuple(std::size_t(0),std::size_t(0),std::size_t(my_lenghts.get_v()/2),std::size_t(0))
            };
    return offsets;
  }

  auto get_offsets_view_split() const {
    auto offsets = std::array {
                std::make_tuple(std::size_t(0),std::size_t(0),std::size_t(0),std::size_t(0)),//V00
                std::make_tuple(std::size_t(0),std::size_t(my_lenghts.get_s()/2),std::size_t(0),std::size_t(0)),//V01
                std::make_tuple(std::size_t(my_lenghts.get_t()/2),std::size_t(my_lenghts.get_s()/2),std::size_t(0),std::size_t(0)),//V11
                std::make_tuple(std::size_t(my_lenghts.get_t()/2),std::size_t(0),std::size_t(0),std::size_t(0))//V10
            };
    return offsets;
  }

public:
  Partitioner(const LightfieldCoordinate<T0> &position,
    const LightfieldDimension<T1> &lengths,
    const LightfieldDimension<T1> &minimum) : 
      my_position(position), 
      my_lenghts(lengths), 
      minimum_partition_dimension(minimum)
    {}


  Partitioner(const std::pair<const LightfieldCoordinate<T0>, const LightfieldDimension<T1>>& position_and_lenghts,
    const LightfieldDimension<T1> &minimum) : 
      my_position(std::get<0>(position_and_lenghts)), 
      my_lenghts(std::get<1>(position_and_lenghts)), 
      minimum_partition_dimension(minimum)
    {}


auto get_lenghts() const {
  return my_lenghts;
}


auto get_position() const {
  return my_position;
}


template<PartitionFlag partition_type> 
auto get_offsets() const {
    if constexpr (partition_type == PartitionFlag::spatialSplit) {
        return get_offsets_spatial_split();
    }
    if constexpr (partition_type == PartitionFlag::viewSplit) {
        return get_offsets_view_split();
    }
}


template<PartitionFlag partition_type>
auto get_positions_and_lenghts() const {
    if constexpr (partition_type == PartitionFlag::spatialSplit) {
        return split_spatially();
    }
    if constexpr(partition_type == PartitionFlag::viewSplit) {
        return split_view();
    }
}


template<PartitionFlag partition_type>
auto is_possible_to_split() const {
    if constexpr (partition_type == PartitionFlag::spatialSplit) {
        return my_lenghts.is_possible_to_split_spatially_u_v(minimum_partition_dimension);
    }
    if constexpr(partition_type == PartitionFlag::viewSplit) {
        return my_lenghts.is_possible_to_split_view_t_s(minimum_partition_dimension);
    }
}

  auto split_spatially() const {
    const auto& [pos_t, pos_s, pos_v, pos_u] = my_position;
    const auto& [t, s, v, u] = my_lenghts;
    auto positions_and_lengths = std::array {
      std::make_pair(LightfieldCoordinate<T0>(pos_t, pos_s, pos_v, pos_u        ), LightfieldDimension<T1>(t, s,   v/2,   u/2)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t, pos_s, pos_v, pos_u+u/2    ), LightfieldDimension<T1>(t, s,   v/2, u-u/2)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t, pos_s, pos_v+v/2, pos_u+u/2), LightfieldDimension<T1>(t, s, v-v/2, u-u/2)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t, pos_s, pos_v+v/2, pos_u    ), LightfieldDimension<T1>(t, s, v-v/2,   u/2))
    };
    return positions_and_lengths;
  }


  auto split_view() const {
    const auto& [pos_t, pos_s, pos_v, pos_u] = my_position;
    const auto& [t, s, v, u] = my_lenghts;
    auto positions_and_lengths = std::array{
      std::make_pair(LightfieldCoordinate<T0>(pos_t    , pos_s    , pos_v, pos_u), LightfieldDimension<T1>(t/2  , s/2  , v, u)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t    , pos_s+s/2, pos_v, pos_u), LightfieldDimension<T1>(t/2  , s-s/2, v, u)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t+t/2, pos_s+s/2, pos_v, pos_u), LightfieldDimension<T1>(t-t/2, s-s/2, v, u)),
      std::make_pair(LightfieldCoordinate<T0>(pos_t+t/2, pos_s    , pos_v, pos_u), LightfieldDimension<T1>(t-t/2, s/2  , v, u))
    };
    return positions_and_lengths;
  }

  template<PartitionFlag partition_type>
  auto get_partitioners_for_splits() const {
    const auto& positions_and_lenghts = this->get_positions_and_lenghts<partition_type>();
    // const auto& offsets = this->get_offsets<partition_type>();

    return std::array{
      Partitioner{positions_and_lenghts[0], minimum_partition_dimension},
      Partitioner{positions_and_lenghts[1], minimum_partition_dimension},
      Partitioner{positions_and_lenghts[2], minimum_partition_dimension},
      Partitioner{positions_and_lenghts[3], minimum_partition_dimension},
    };
  }

};

  #endif /* end of include guard: JPLM_LIB_PART2_ENCODER_TRANSFORMMODE_PARTITIONER_H__ */