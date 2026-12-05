
#ifndef JPLM_LIB_PART2_COMMON_PADDING_H__
#define JPLM_LIB_PART2_COMMON_PADDING_H__

#include <cstring>
#include <numeric>
#include <cstring>
#include "DCT4DCoefficientsManager.h"
#include <vector>

class PaddingManager {
  private:
    //n = size of the dct, v = size of the input array

    //N =4
    static const double n4_v2[2][2];
    static const double n4_v3[1][3];

    static const double n4_v2_without_order[2][2];
    static const double n4_v3_without_order[1][3];

    static const unsigned int n4_v2_order[2];
    static const unsigned int n4_v3_order[1];

    //N = 8
    static const double n8_v5[3][5];
    static const double n8_v6[2][6];
    static const double n8_v7[1][7];

    static const double n8_v5_without_order[3][5];
    static const double n8_v6_without_order[2][6];
    static const double n8_v7_without_order[1][7];

    static const unsigned int n8_v5_order[3];
    static const unsigned int n8_v6_order[2];
    static const unsigned int n8_v7_order[1];

    //N = 16
    static const double n16_v9[7][9];
    static const double n16_v10[6][10];
    static const double n16_v11[5][11];
    static const double n16_v12[4][12];
    static const double n16_v13[3][13];
    static const double n16_v14[2][14];
    static const double n16_v15[1][15];

    static const double n16_v9_without_order[7][9];
    static const double n16_v10_without_order[6][10];
    static const double n16_v11_without_order[5][11];
    static const double n16_v12_without_order[4][12];
    static const double n16_v13_without_order[3][13];
    static const double n16_v14_without_order[2][14];
    static const double n16_v15_without_order[1][15];

    static const unsigned int n16_v9_order[7];
    static const unsigned int n16_v10_order[6];
    static const unsigned int n16_v11_order[5];
    static const unsigned int n16_v12_order[4];
    static const unsigned int n16_v13_order[3];
    static const unsigned int n16_v14_order[2];
    static const unsigned int n16_v15_order[1];

    //N = 32
    static const double n32_v17[15][17];
    static const double n32_v18[14][18];
    static const double n32_v19[13][19];
    static const double n32_v20[12][20];
    static const double n32_v21[11][21];
    static const double n32_v22[10][22];
    static const double n32_v23[9][23];
    static const double n32_v24[8][24];
    static const double n32_v25[7][25];
    static const double n32_v26[6][26];
    static const double n32_v27[5][27];
    static const double n32_v28[4][28];
    static const double n32_v29[3][29];
    static const double n32_v30[2][30];
    static const double n32_v31[1][31];

    static const unsigned int n32_v17_order[15];
    static const unsigned int n32_v18_order[14];
    static const unsigned int n32_v19_order[13];
    static const unsigned int n32_v20_order[12];
    static const unsigned int n32_v21_order[11];
    static const unsigned int n32_v22_order[10];
    static const unsigned int n32_v23_order[9];
    static const unsigned int n32_v24_order[8];
    static const unsigned int n32_v25_order[7];
    static const unsigned int n32_v26_order[6];
    static const unsigned int n32_v27_order[5];
    static const unsigned int n32_v28_order[4];
    static const unsigned int n32_v29_order[3];
    static const unsigned int n32_v30_order[2];
    static const unsigned int n32_v31_order[1];
   
    static const double* coefficients_look_up_table[];
    static const unsigned int* order_look_up_table[];

    static const double* coefficients_look_up_table_without_order[];

    static const double* composite_look_up_table[];

    static DCT4DCoefficientsManager& manager;
    static DCT4DCoefficientsManager& inverse_manager;

    static const std::vector<double>& unordered_padding_matrix(std::size_t size);

    struct CompositeMatrices {
        std::vector<double> forward;
    };
    static const CompositeMatrices& composite_matrices(std::size_t size);

  public:
    static bool use_order;

    static bool use_composite;

    static bool enabled;

    static void transform(double *src, double *dstn, std::size_t size, double weight, std::size_t stride, bool forward);

    PaddingManager() {}

    ~PaddingManager() {}

    static void do_padding(double *src, double *dstn, std::size_t size, double weight, std::size_t stride);

    static void undo_padding(double *src, double *dstn, std::size_t size, double weight, std::size_t stride);

    static void do_padding_without_order(double *src, double *dstn, std::size_t size, double weight, std::size_t stride);

    static void do_padding_composite(double *src, double *dstn, std::size_t size, double weight, std::size_t stride);

    static std::size_t next_power_of_2(std::size_t n);
};


#endif /* end of include guard: JPLM_LIB_PART2_COMMON_PADDING_H__ */