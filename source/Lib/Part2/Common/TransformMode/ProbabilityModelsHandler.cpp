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

/** \file     ProbabilityModelsHandler.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2024-02-29
 */

#include "ProbabilityModelsHandler.h"


void ProbabilityModelsHandler::reset() {
  for (auto& probability_model : probability_models_array) {
    probability_model.reset();
  }
}


double ProbabilityModelsHandler::get_rate_of_model_and_update(bool bit, std::size_t bit_position, std::size_t stride) {
  if (bit) {
      return get_rate_of_model_and_update<1>(bit_position, stride);
  }
  return get_rate_of_model_and_update<0>(bit_position, stride);
}


double ProbabilityModelsHandler::get_split_rate(std::size_t bitplane, bool significance) {
  const auto context = (bitplane << 1) + SPLIT_PROB_MODEL_INDEX;
  auto rate = probability_models_array[context].get_rate<0>() +
              probability_models_array[context + 1].get_rate(significance);
  probability_models_array[context].update<0>();
  probability_models_array[context + 1].update(significance);
  return rate;
}


ProbabilityModel& ProbabilityModelsHandler::operator[](std::size_t index) {
  return probability_models_array[index];
}


const ProbabilityModel& ProbabilityModelsHandler::operator[](std::size_t index) const {
  return probability_models_array[index];
}