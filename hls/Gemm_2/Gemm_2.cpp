
#include <hls_stream.h>
#include <ap_fixed.h>

#include "my_types_Gemm_2.h"
#include "Gemm_2.h"
#include "parameters_Gemm_2.h"
#include "layer_sizes_Gemm_2.h"
using namespace hls;


void Gemm_2(stream<ACT_r1> &input_0, stream <ACT_g2> &output_0){
#pragma HLS INTERFACE ap_ctrl_none port=return		

const COEFF_g2 weight[in_s_g2][out_s_g2]	= WEIGHT_Gemm_2;
const COEFF_g2 bias[out_s_g2] = BIAS_Gemm_2;
	ITER in;
	ITER hkern;
	ITER wkern;
	
	ACT_r1 in_val;
	ACT_mac out_val[out_s_g2];
	
	//Init out_val
	for(wkern=0; wkern<out_s_g2; wkern++){
		out_val[wkern] = bias[wkern];
	}
	
	//for each input data
	for(in=0; in<in_s_g2; in++){
		hkern = ((in%in_s_d_g2)*(in_s_h_g2*in_s_w_g2)) + in/in_s_d_g2;
		//NOTA: C tra interi arrotonda per difetto in quanto scarta la parte decimale
		//In generale si potrebbe pensare di riordinare weights in funzione di come arrivano i dati
		input_0.read(in_val);
		for(wkern=0; wkern<out_s_g2; wkern++){
			// native widths: the product is exact, the accumulator holds the exact sum
			out_val[wkern] += weight[in][wkern] * in_val;
		}
	}
	
	for(wkern=0; wkern<out_s_g2; wkern++){
		output_0.write((ACT_g2)out_val[wkern]);
	}
}
