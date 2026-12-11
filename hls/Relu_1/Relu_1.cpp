
#include <hls_stream.h>
#include <ap_fixed.h>
#include "my_types_Relu_1.h"
#include "layer_sizes_Relu_1.h"
#include "Relu_1.h"
using namespace hls;

void Relu_1(stream< ACT_g1 > &input_0, stream< ACT_r1 > &output_0) {
#pragma HLS INTERFACE ap_ctrl_none port=return
	ITER i, j, k;
	ACT_g1 in_mac;
	ACT_r1	out_act;
	for(i=0; i<out_s_h_r1; i++){
		for(j=0; j<out_s_w_r1; j++){
			for(k=0; k<out_s_d_r1; k++){
				input_0.read(in_mac);
				out_act = in_mac > 0 ? (ACT_r1) in_mac : (ACT_r1) 0;
				output_0.write(out_act);
			}
		}
	}
}
