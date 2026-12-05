#include "FixedPointDCT4D.h"
#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>

namespace FixedPointDCT4D {

std::vector<int64_t> matrix(int f, int n, double weight) {
  const double pi = 3.14159265358979323846;
  const double scale = (double) (1LL << f);  // 2^f

  std::vector<int64_t> T(n * n);
  for (int k = 0; k < n; k++) {
    for (int j = 0; j < n; j++) {
      // value of the DCT matrix, with the same formula as the one in DCT4DCoefficientsManager.cpp
      double value;
      if (k == 0) {
        value = 1.0;
      } else {
        value = std::sqrt(2.0) * std::cos(pi * (k * (2.0 * j + 1.0)) / (2.0 * n));
      }
      // multiplies the value by the weight (which is 1 when all blocks have the same size) and by 2^f,
      // then rounds it to the nearest integer (std::llround returns a long long)
      T[k * n + j] = std::llround(weight * value * scale);
    }
  }
  return T;
}


// Biggest sum of absolute values in one row of the matrix.
// It is used to know how big the result of a pass can get.
static int64_t biggest_row_sum(const std::vector<int64_t>& T, int n) {
  int64_t biggest = 0;
  for (int k = 0; k < n; k++) {
    int64_t row_sum = 0;
    for (int j = 0; j < n; j++) {
      row_sum += std::llabs(T[k * n + j]);
    }
    if (row_sum > biggest) {
      biggest = row_sum;
    }
  }
  return biggest;
}


// Applies the 1D DCT (matrix T) to every line of the block along one dimension
// (0 = t, 1 = s, 2 = v, 3 = u). After multiplying a line by T, each result is divided by 2^shift,
// rounding to the nearest integer.
static void dct_pass(std::vector<int64_t>& data, const std::array<std::size_t, 4>& lengths, int dimension,
    const std::vector<int64_t>& T, int shift) {
  // the block is stored as data[t][s][v][u], so this is how far apart two neighbour samples are in each dimension
  std::size_t strides[4];
  strides[0] = lengths[1] * lengths[2] * lengths[3];  // t
  strides[1] = lengths[2] * lengths[3];               // s
  strides[2] = lengths[3];                            // v
  strides[3] = 1;                                     // u

  const int n = lengths[dimension];
  const std::size_t stride = strides[dimension];

  // adding half of 2^shift before shifting makes the shift round instead of just cutting off the bits
  int64_t half = 0;
  if (shift > 0) {
    half = (int64_t) 1 << (shift - 1);
  }

  std::vector<int64_t> line(n);
  for (std::size_t t = 0; t < lengths[0]; t++) {
    for (std::size_t s = 0; s < lengths[1]; s++) {
      for (std::size_t v = 0; v < lengths[2]; v++) {
        for (std::size_t u = 0; u < lengths[3]; u++) {
          // a line starts where the coordinate of the dimension being transformed is 0
          std::size_t position[4] = {t, s, v, u};
          if (position[dimension] != 0) {
            continue;
          }
          std::size_t start = t * strides[0] + s * strides[1] + v * strides[2] + u;

          // copies the line, so that it is not overwritten while the results are written
          for (int j = 0; j < n; j++) {
            line[j] = data[start + j * stride];
          }

          // coefficient k = sum of T[k][j] * sample j (equation of the DCT)
          for (int k = 0; k < n; k++) {
            int64_t sum = 0;
            for (int j = 0; j < n; j++) {
              sum += T[k * n + j] * line[j];
            }
            data[start + k * stride] = (sum + half) >> shift;
          }
        }
      }
    }
  }
}


std::vector<int32_t> forward(const std::vector<int32_t>& block, const std::array<std::size_t, 4>& lengths,
    const std::array<double, 4>& weights, int f) {
  // the passes are done in the same order as the floating-point code: u, v, s and t
  const int dimensions[4] = {3, 2, 1, 0};

  // each multiplication by the matrix makes the values 2^f times bigger, so the result of each pass is shifted
  // back. The first pass is not shifted, so the values keep f fractional bits between the passes, and the last
  // pass removes all of them, giving integer coefficients like the floating-point DCT (after its rounding).
  const int shifts[4] = {0, f, f, 2 * f};

  std::vector<int64_t> matrices[4];
  for (int p = 0; p < 4; p++) {
    int d = dimensions[p];
    matrices[p] = matrix(f, lengths[d], weights[d]);
  }

  // Overflow check: before doing anything, calculates the biggest value that each pass could produce
  // (biggest input x biggest row sum of the matrix) and stops if it could go over 2^62.
  // The values are kept in a double here, because they are only an estimate and can be very big.
  double biggest_value = 1.0;
  for (std::size_t i = 0; i < block.size(); i++) {
    double sample = std::fabs((double) block[i]);
    if (sample > biggest_value) {
      biggest_value = sample;
    }
  }
  for (int p = 0; p < 4; p++) {
    int n = lengths[dimensions[p]];
    biggest_value = biggest_value * (double) biggest_row_sum(matrices[p], n);
    if (biggest_value >= std::pow(2.0, 62)) {
      throw std::overflow_error(
          "Fixed-point DCT: " + std::to_string(f) + " fractional bits are too many for this block size");
    }
    // after the shift (+1 because of the rounding)
    biggest_value = biggest_value / (double) (1LL << shifts[p]) + 1.0;
  }

  // the passes are done with 64-bit integers, then the coefficients are copied back to 32 bits
  std::vector<int64_t> data(block.begin(), block.end());
  for (int p = 0; p < 4; p++) {
    dct_pass(data, lengths, dimensions[p], matrices[p], shifts[p]);
  }

  std::vector<int32_t> coefficients(data.size());
  for (std::size_t i = 0; i < data.size(); i++) {
    coefficients[i] = (int32_t) data[i];
  }
  return coefficients;
}

}  // namespace FixedPointDCT4D
