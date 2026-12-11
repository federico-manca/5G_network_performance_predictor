
#ifndef MY_TYPES_Relu_1_S
#define MY_TYPES_Relu_1_S
    #include <ap_fixed.h>
    #include "layer_sizes_Relu_1.h"
    // types of this layer
    typedef ap_fixed< 32, 16, AP_RND_CONV, AP_SAT>  ACT_mac;
    typedef ap_fixed< 17, 9, AP_RND_CONV, AP_SAT>  ACT_r1;

    // types of previous layer
    typedef ap_fixed< 26, 15, AP_RND_CONV, AP_SAT>  ACT_g1;
    typedef ap_fixed< 8, 5, AP_RND_CONV, AP_SAT>  COEFF_g1;
    typedef short ITER;
#endif
