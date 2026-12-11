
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
#pragma HLS ARRAY_PARTITION variable=weight cyclic factor=GEMM_UNROLL dim=2
#pragma HLS ARRAY_PARTITION variable=bias cyclic factor=GEMM_UNROLL dim=1
	ITER in;
	ITER wkern;
	
	ACT_in in_val;
	ACT_mac out_val[out_s_g0];
#pragma HLS ARRAY_PARTITION variable=out_val cyclic factor=GEMM_UNROLL dim=1
	
	//Init out_val
	for(wkern=0; wkern<out_s_g0; wkern++){
#pragma HLS UNROLL factor=GEMM_UNROLL
		out_val[wkern] = bias[wkern];
	}
	
	// One flat pipelined loop over (input, chunk of GEMM_UNROLL outputs): pipeline fill paid once.
	// ponytail: relies on out_s/GEMM_UNROLL >= pipeline depth for the out_val RAW distance; II report shows if not.
	const ITER chunks = out_s_g0 / GEMM_UNROLL;
	ITER c = 0;
	in = 0;
	for(ITER k=0; k<in_s_g0*chunks; k++){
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
	
	for(wkern=0; wkern<out_s_g0; wkern++){
		output_0.write((ACT_g0)out_val[wkern]);
	}
}
