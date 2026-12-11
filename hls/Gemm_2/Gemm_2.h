
#ifndef Gemm_2_H
#define Gemm_2_H
	#include <hls_stream.h>
	#include "my_types_Gemm_2.h"
	using namespace hls;
	void Gemm_2 (stream<ACT_r1> &input_0, stream <ACT_g2> &output_0);
#endif
