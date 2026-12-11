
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
#pragma HLS ARRAY_PARTITION variable=weight cyclic factor=GEMM_UNROLL dim=2
#pragma HLS ARRAY_PARTITION variable=bias cyclic factor=GEMM_UNROLL dim=1
	ITER in;
	ITER wkern;
	
	ACT_r0 in_val;
	ACT_mac out_val[out_s_g1];
#pragma HLS ARRAY_PARTITION variable=out_val cyclic factor=GEMM_UNROLL dim=1
	
	//Init out_val
	for(wkern=0; wkern<out_s_g1; wkern++){
#pragma HLS UNROLL factor=GEMM_UNROLL
		out_val[wkern] = bias[wkern];
	}
	
	// One flat pipelined loop over (input, chunk of GEMM_UNROLL outputs): pipeline fill paid once.
	// ponytail: relies on out_s/GEMM_UNROLL >= pipeline depth for the out_val RAW distance; II report shows if not.
	const ITER chunks = out_s_g1 / GEMM_UNROLL;
	ITER c = 0;
	in = 0;
	for(ITER k=0; k<in_s_g1*chunks; k++){
#pragma HLS PIPELINE II=1
#pragma HLS DEPENDENCE variable=out_val inter false
		if(c == 0) input_0.read(in_val);
		for(ITER u=0; u<GEMM_UNROLL; u++){
#pragma HLS UNROLL
			// native widths: the product is exact, the accumulator holds the exact sum
			out_val[c*GEMM_UNROLL+u] += weight[in][c*GEMM_UNROLL+u] * in_val;
		}
		if(c == chunks-1){ c = 0; in++; } else c++;
	}
	
	for(wkern=0; wkern<out_s_g1; wkern++){
		output_0.write((ACT_g1)out_val[wkern]);
	}
}
