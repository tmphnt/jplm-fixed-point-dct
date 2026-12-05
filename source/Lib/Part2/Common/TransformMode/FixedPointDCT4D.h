#ifndef JPLM_LIB_PART2_COMMON_TRANSFORMMODE_FIXEDPOINTDCT4D_H__
#define JPLM_LIB_PART2_COMMON_TRANSFORMMODE_FIXEDPOINTDCT4D_H__

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

// Fixed-point version of the forward 4D DCT.
// It is only used by the encoder, when the option fixed_point_fractional_bits is bigger than 0.
// The decoder is not changed, so it still uses the floating-point inverse DCT of the JPLM.
namespace FixedPointDCT4D {

// largest number of fractional bits accepted by the encoder option
// (with more than this, the sums could overflow the 64-bit integers)
const int max_fractional_bits = 18;

// creates the n x n DCT matrix with integer values: each value is multiplied by the weight and by 2^f
// and then rounded. Row k of the matrix is frequency k.
std::vector<int64_t> matrix(int f, int n, double weight);

// applies the 4D DCT to a block, using f fractional bits.
// lengths and weights are in the order t, s, v, u (the weights are the ones the JPLM uses for each block size).
// throws std::overflow_error if the sums could get too big for 64-bit integers
std::vector<int32_t> forward(const std::vector<int32_t>& block, const std::array<std::size_t, 4>& lengths,
    const std::array<double, 4>& weights, int f);

}  // namespace FixedPointDCT4D

#endif
