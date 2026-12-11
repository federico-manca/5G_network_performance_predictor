
#ifndef MY_TYPES_Gemm_2_S
#define MY_TYPES_Gemm_2_S
    #include <ap_fixed.h>
    #include "layer_sizes_Gemm_2.h"
    // types of this layer
    typedef ap_fixed< 26, 15>  ACT_mac;
    typedef ap_fixed< 26, 15, AP_RND_CONV, AP_SAT>  ACT_g2;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g2;

    // types of previous layer
    typedef ap_fixed< 17, 9, AP_RND_CONV, AP_SAT>  ACT_r1;
    typedef short ITER;
#endif
