
#include <hls_stream.h>
#include <ap_fixed.h>

#include "my_types_Gemm_0.h"
#include "Gemm_0.h"
#include "parameters_Gemm_0.h"
#include "layer_sizes_Gemm_0.h"
using namespace hls;


void Gemm_0(stream<ACT_in> &input_0, stream <ACT_g0> &output_0){
#pragma HLS INTERFACE ap_ctrl_none port=return		

const COEFF_g0 weight[in_s_g0][out_s_g0]	= WEIGHT_Gemm_0;
const COEFF_g0 bias[out_s_g0] = BIAS_Gemm_0;
	ITER in;
	ITER hkern;
	ITER wkern;
	
	ACT_in in_val;
	ACT_mac out_val[out_s_g0];
	
	//Init out_val
	for(wkern=0; wkern<out_s_g0; wkern++){
		out_val[wkern] = bias[wkern];
	}
	
	//for each input data
	for(in=0; in<in_s_g0; in++){
		hkern = ((in%in_s_d_g0)*(in_s_h_g0*in_s_w_g0)) + in/in_s_d_g0;
		//NOTA: C tra interi arrotonda per difetto in quanto scarta la parte decimale
		//In generale si potrebbe pensare di riordinare weights in funzione di come arrivano i dati
		input_0.read(in_val);
		for(wkern=0; wkern<out_s_g0; wkern++){
			// native widths: the product is exact, the accumulator holds the exact sum
			out_val[wkern] += weight[in][wkern] * in_val;
		}
	}
	
	for(wkern=0; wkern<out_s_g0; wkern++){
		output_0.write((ACT_g0)out_val[wkern]);
	}
}
