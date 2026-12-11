
#ifndef MY_TYPES_Gemm_0_S
#define MY_TYPES_Gemm_0_S
    #include <ap_fixed.h>
    #include "layer_sizes_Gemm_0.h"
    // types of this layer
    typedef ap_fixed< 38, 19>  ACT_mac;
    typedef ap_fixed< 38, 19, AP_RND_CONV, AP_SAT>  ACT_g0;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g0;

    // types of previous layer
    typedef ap_fixed< 32, 16, AP_RND_CONV, AP_SAT>  ACT_in;
    typedef short ITER;
#endif
