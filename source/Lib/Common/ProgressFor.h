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

/** \file     ProgressFor.h
 *  \brief    
 *  \details  
 *  \author   Ismael Seidel <ismael.seidel@ufsc.br>
 *  \date     2025-07-22
 */

 #ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PROGRESSFOR_H__
 #define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PROGRESSFOR_H__

#include <vector>

#include "Lib/Common/ProgressCallback.h"

template<bool EnableProgress = true, typename Container, typename Func>
void parallel_for_with_progress(const Container& container, int num_threads, Func&& func, 
                                std::vector<ProgressCallback> callbacks = {}) {
    const int total_items = container.size();
    
    if constexpr (EnableProgress) {
        std::atomic<int> progress_counter{0};
        std::atomic<bool> done{false};
        
        // Progress updater thread
        std::thread progress_thread([&]() {
            while (!done.load()) {
                int current = progress_counter.load();
                double progress_ratio = static_cast<double>(current) / total_items;
                
                // Call all callbacks dynamically
                for (const auto& callback : callbacks) {
                    callback(current, total_items, progress_ratio);
                }
                
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
            }
        });
        
        // Ensure cleanup happens
        auto cleanup = [&]() {
            done = true;
            progress_thread.join();
            
            // Final callback for all
            for (const auto& callback : callbacks) {
                callback(total_items, total_items, 1.0);
            }
            
            std::cerr << std::endl;
        };
        
        try {
            #pragma omp parallel for num_threads(num_threads)
            for (const auto& item : container) {
                func(item);
                ++progress_counter;
            }
            cleanup();
        } catch (...) {
            cleanup();
            throw;
        }
    } else {
        // No progress bar - just run the loop
        // callbacks parameter is completely ignored at compile time
        #pragma omp parallel for num_threads(num_threads)
        for (const auto& item : container) {
            func(item);
        }
    }
}

#endif /* end of include guard: JPLM_LIB_PART2_COMMON_TRANSFORMMODE_PROGRESSFOR_H__ */