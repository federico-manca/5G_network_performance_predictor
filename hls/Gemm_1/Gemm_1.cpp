
#include <hls_stream.h>
#include <ap_fixed.h>

#include "my_types_Gemm_1.h"
#include "Gemm_1.h"
#include "parameters_Gemm_1.h"
#include "layer_sizes_Gemm_1.h"
using namespace hls;


void Gemm_1(stream<ACT_r0> &input_0, stream <ACT_g1> &output_0){
#pragma HLS INTERFACE ap_ctrl_none port=return		

const COEFF_g1 weight[in_s_g1][out_s_g1]	= WEIGHT_Gemm_1;
const COEFF_g1 bias[out_s_g1] = BIAS_Gemm_1;
	ITER in;
	ITER hkern;
	ITER wkern;
	
	ACT_r0 in_val;
	ACT_mac out_val[out_s_g1];
	
	//Init out_val
	for(wkern=0; wkern<out_s_g1; wkern++){
		out_val[wkern] = bias[wkern];
	}
	
	//for each input data
	for(in=0; in<in_s_g1; in++){
		hkern = ((in%in_s_d_g1)*(in_s_h_g1*in_s_w_g1)) + in/in_s_d_g1;
		//NOTA: C tra interi arrotonda per difetto in quanto scarta la parte decimale
		//In generale si potrebbe pensare di riordinare weights in funzione di come arrivano i dati
		input_0.read(in_val);
		for(wkern=0; wkern<out_s_g1; wkern++){
			// native widths: the product is exact, the accumulator holds the exact sum
			out_val[wkern] += weight[in][wkern] * in_val;
		}
	}
	
	for(wkern=0; wkern<out_s_g1; wkern++){
		output_0.write((ACT_g1)out_val[wkern]);
	}
}
