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

/** \file     JPLMEncoderConfigurationLightField4DTransformMode.cpp
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-03-08
 */

#include "JPLMEncoderConfigurationLightField4DTransformMode.h"


bool JPLMEncoderConfigurationLightField4DTransformMode::show_error_estimate()
    const noexcept {
  return show_estimated_error_flag;
}


bool JPLMEncoderConfigurationLightField4DTransformMode::
    insert_codestream_pointer_set() const noexcept {
  return insert_codestream_pointer_set_flag;
}


bool JPLMEncoderConfigurationLightField4DTransformMode::
    auto_codestream_pointer_set() const noexcept {
  return auto_codestream_pointer_set_flag;
}


CompressionTypeLightField
JPLMEncoderConfigurationLightField4DTransformMode::get_compression_type()
    const {
  return CompressionTypeLightField::transform_mode;
}


void JPLMEncoderConfigurationLightField4DTransformMode::set_lambda(double lambda) {
  this->lambda = lambda;
}


double JPLMEncoderConfigurationLightField4DTransformMode::get_lambda() const {
  return lambda;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_minimal_transform_size_intra_view_vertical() {
  return minimal_transform_size_intra_view_vertical_v;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_maximal_transform_size_intra_view_vertical() {
  return maximal_transform_size_intra_view_vertical_v;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_minimal_transform_size_intra_view_horizontal() {
  return minimal_transform_size_intra_view_horizontal_u;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_maximal_transform_size_intra_view_horizontal() {
  return maximal_transform_size_intra_view_horizontal_u;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_minimal_transform_size_inter_view_vertical() {
  return minimal_transform_size_inter_view_vertical_t;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_maximal_transform_size_inter_view_vertical() {
  return maximal_transform_size_inter_view_vertical_t;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_minimal_transform_size_inter_view_horizontal() {
  return minimal_transform_size_inter_view_horizontal_s;
}


uint32_t JPLMEncoderConfigurationLightField4DTransformMode::
    get_maximal_transform_size_inter_view_horizontal() {
  return maximal_transform_size_inter_view_horizontal_s;
}


double JPLMEncoderConfigurationLightField4DTransformMode::
    get_transform_scale_inter_view_vertical_t() const {
  return transform_scale_t;
}


double JPLMEncoderConfigurationLightField4DTransformMode::
    get_transform_scale_inter_view_horizontal_s() const {
  return transform_scale_s;
}


double JPLMEncoderConfigurationLightField4DTransformMode::
    get_transform_scale_intra_view_vertical_v() const {
  return transform_scale_v;
}


double JPLMEncoderConfigurationLightField4DTransformMode::
    get_transform_scale_intra_view_horizontal_u() const {
  return transform_scale_u;
}


double JPLMEncoderConfigurationLightField4DTransformMode::
    get_scaling_factor_for_colour_component(uint32_t colour_component_index) const {
      const auto& colour_component_index_str = std::to_string(colour_component_index);
      if (scaling_factor_for_colour_component_map.find(colour_component_index_str) == 
      scaling_factor_for_colour_component_map.end()) {
        return default_scaling_factor_for_colour_component;
      }
    return scaling_factor_for_colour_component_map.at(colour_component_index_str);
}


std::tuple<double, double, double, double> JPLMEncoderConfigurationLightField4DTransformMode::
    get_transform_scale() const {
  return std::make_tuple(
    this->get_transform_scale_inter_view_vertical_t(),
    this->get_transform_scale_inter_view_horizontal_s(),
    this->get_transform_scale_intra_view_vertical_v(),
    this->get_transform_scale_intra_view_horizontal_u()
  );
}


BorderBlocksPolicy
JPLMEncoderConfigurationLightField4DTransformMode::get_border_blocks_policy() {
  return border_policy;
}


bool JPLMEncoderConfigurationLightField4DTransformMode::get_composite_padding() const noexcept {
  return composite_padding;
}


int JPLMEncoderConfigurationLightField4DTransformMode::get_fixed_point_fractional_bits() const noexcept {
  return fixed_point_fractional_bits;
}


void JPLMEncoderConfigurationLightField4DTransformMode::init_transform_size() {
  IntraView transform_size_maximum_intra_view{
      get_maximal_transform_size_intra_view_vertical(),
      get_maximal_transform_size_intra_view_horizontal()};
  InterView transform_size_maximum_inter_view{
      get_maximal_transform_size_inter_view_vertical(),
      get_maximal_transform_size_inter_view_horizontal()};
  IntraView transform_size_minimum_intra_view{
      get_minimal_transform_size_intra_view_vertical(),
      get_minimal_transform_size_intra_view_horizontal()};
  InterView transform_size_minimum_inter_view{
      get_minimal_transform_size_inter_view_vertical(),
      get_minimal_transform_size_inter_view_horizontal()};
  Maximum maximum{
      transform_size_maximum_intra_view, transform_size_maximum_inter_view};
  Minimum minimum{
      transform_size_minimum_intra_view, transform_size_minimum_inter_view};
  TransformSize t{maximum, minimum};
  this->transform_size = t;
}


std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>
JPLMEncoderConfigurationLightField4DTransformMode::get_maximal_transform_sizes()
    const {
  return {maximal_transform_size_inter_view_vertical_t,
      maximal_transform_size_inter_view_horizontal_s,
      maximal_transform_size_intra_view_vertical_v,
      maximal_transform_size_intra_view_horizontal_u};
}


LightfieldDimension<uint32_t>
JPLMEncoderConfigurationLightField4DTransformMode::
    get_maximal_transform_dimension() const {
  return {get_maximal_transform_sizes()};
}


std::tuple<double, double, double, double>
JPLMEncoderConfigurationLightField4DTransformMode::get_transform_scalings()
    const {
  return {transform_scale_t, transform_scale_s, transform_scale_v,
      transform_scale_u};
}


std::tuple<uint32_t, uint32_t, uint32_t, uint32_t>
JPLMEncoderConfigurationLightField4DTransformMode::get_minimal_transform_sizes()
    const {
  return {minimal_transform_size_inter_view_vertical_t,
      minimal_transform_size_inter_view_horizontal_s,
      minimal_transform_size_intra_view_vertical_v,
      minimal_transform_size_intra_view_horizontal_u};
}


LightfieldDimension<uint32_t>
JPLMEncoderConfigurationLightField4DTransformMode::
    get_minimal_transform_dimension() const {
  return {get_minimal_transform_sizes()};
}
