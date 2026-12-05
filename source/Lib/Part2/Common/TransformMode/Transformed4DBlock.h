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

/** \file     Transformed4DBlock.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2019-03-19
 */

#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_TRANSFORMED4DBLOCKDOUBLE_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_TRANSFORMED4DBLOCKDOUBLE_H__


#include <math.h>  //required for sqrt computation
#include <algorithm>  //for std::max
#include <cstring>
#include <functional>
#include <iostream>
#include <memory>  //for unique_ptr, make_unique
#include <numeric>  //for inner_product
#include <tuple>
#include <utility>

#include "Lib/Part2/Common/TransformMode/Block4D.h"


class Transformed4DBlock : public Block4D {
 private:  
  mutable std::vector<double> temp_double; // mutable as it is just a scratchpad memory.


  void alloc_temp();


  /**
 * @brief This function makes a copy from elements in the 4D space to a temporary and linear array of elements.
 * @details [long description]
 * 
 * @param ptr Pointer to the first element to be copied in the temp array.
 * @param ptr_forward_stride How many elements to skip until finding the next one to be copied
 * @param num_elements The total number of elements to be copied
 */
  void copy_values_to_temp(const double* ptr, std::size_t ptr_forward_stride, std::size_t num_elements) const;


  //weight is scale
  std::vector<double> generic_4d_separable_transform_in_1d(const std::vector<double>& src_data, double weight, bool forward, const double* coefficients, 
      std::size_t max_a, std::size_t max_b, std::size_t max_c, std::size_t max_d, 
      std::size_t stride_a, std::size_t stride_b, std::size_t stride_c, std::size_t stride_d) const;


 protected:
  Transformed4DBlock(const Block4D& block);


  void do_4d_transform(const std::vector<block4DElementType>& src_data, double scaling_factor, bool forward,
      const std::tuple<const double*, const double*, const double*, const double*> coefficients,
      const std::tuple<double, double, double, double> transform_weights = std::make_tuple(1.0, 1.0, 1.0, 1.0));


 public:
  Transformed4DBlock(const Block4D& block, double scaling_factor, 
      const std::tuple<const double*, const double*, const double*, const double*> coefficients,
      const std::tuple<double, double, double, double> transform_gains);


  Transformed4DBlock(Block4D&& source);


  //move constructor
  Transformed4DBlock(Transformed4DBlock&& other);


  virtual ~Transformed4DBlock() = default;


  std::size_t get_energy() const;


  bool operator==(const Block4D& block) const;


  Block4D inverse(double scaling_factor, 
                  const std::tuple<const double*, const double*, const double*, const double*> coefficients,
                  const std::tuple<double, double, double, double> transform_gains);

};

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_TRANSFORMED4DBLOCKDOUBLE_H__ */
