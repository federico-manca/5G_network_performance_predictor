
#include <hls_stream.h>
#include <ap_fixed.h>
#include "my_types_Relu_0.h"
#include "layer_sizes_Relu_0.h"
#include "Relu_0.h"
using namespace hls;

void Relu_0(stream< ACT_g0 > &input_0, stream< ACT_r0 > &output_0) {
#pragma HLS INTERFACE ap_ctrl_none port=return
	ITER i, j, k;
	ACT_g0 in_mac;
	ACT_r0	out_act;
	for(i=0; i<out_s_h_r0; i++){
		for(j=0; j<out_s_w_r0; j++){
			for(k=0; k<out_s_d_r0; k++){
				input_0.read(in_mac);
				out_act = in_mac > 0 ? (ACT_r0) in_mac : (ACT_r0) 0;
				output_0.write(out_act);
			}
		}
	}
}
