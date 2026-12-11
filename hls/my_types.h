
#ifndef MY_TYPES_H
#define MY_TYPES_H
#include <ap_fixed.h>
#include "my_sizes.h" 

    typedef ap_fixed< 32, 16, AP_RND_CONV, AP_SAT>  ACT_mac;
    typedef ap_fixed< 32, 16, AP_RND_CONV, AP_SAT>  ACT_in;

                
// Gemm_0 types
    typedef ap_fixed< 38, 19, AP_RND_CONV, AP_SAT>  ACT_g0;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g0;

// Relu_0 types
    typedef ap_fixed< 17, 9, AP_RND_CONV, AP_SAT>  ACT_r0;

// Gemm_1 types
    typedef ap_fixed< 26, 15, AP_RND_CONV, AP_SAT>  ACT_g1;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g1;

// Relu_1 types
    typedef ap_fixed< 17, 9, AP_RND_CONV, AP_SAT>  ACT_r1;

// Gemm_2 types
    typedef ap_fixed< 26, 15, AP_RND_CONV, AP_SAT>  ACT_g2;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g2;

#endif
                