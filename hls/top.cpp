// Top-level HLS wrapper around the QONNX2MDC-generated layers.
// Ports: INPUT_ARRAY (ap_memory, Q16.16), OUTPUT_ARRAY (ap_vld, Q16.16), ap_ctrl_hs.
//
// Layer headers are not included: each my_types_<layer>.h defines its own ACT_mac,
// so they clash in one translation unit. Prototypes use the global my_types.h.
#include <hls_stream.h>
#include <ap_fixed.h>

#include "my_types.h"
#include "my_sizes.h"

using namespace hls;

#define N_INPUT  in_s_g0
#define N_OUTPUT out_s_g2

void Gemm_0(stream<ACT_in> &input_0, stream<ACT_g0> &output_0);
void Relu_0(stream<ACT_g0> &input_0, stream<ACT_r0> &output_0);
void Gemm_1(stream<ACT_r0> &input_0, stream<ACT_g1> &output_0);
void Relu_1(stream<ACT_g1> &input_0, stream<ACT_r1> &output_0);
void Gemm_2(stream<ACT_r1> &input_0, stream<ACT_g2> &output_0);

static void array_to_stream(ACT_in *array, stream<ACT_in> &out_stream)
{
    for (int i = 0; i < N_INPUT; i++)
        out_stream.write(array[i]);
}

static void stream_to_array(ACT_mac *array, stream<ACT_g2> &in_stream)
{
    for (int i = 0; i < N_OUTPUT; i++)
        array[i] = in_stream.read();  // ap_fixed<26,15> -> <32,16>: exact
}

void top_vg(ACT_in INPUT_ARRAY[N_INPUT], ACT_mac OUTPUT_ARRAY[N_OUTPUT])
{
    #pragma HLS INTERFACE ap_memory port=INPUT_ARRAY
    #pragma HLS INTERFACE ap_memory port=OUTPUT_ARRAY
    #pragma HLS INTERFACE ap_ctrl_hs port=return
    #pragma HLS DATAFLOW

    stream<ACT_in> input_stream("input_stream");
    stream<ACT_g0> g0_stream("g0_stream");
    stream<ACT_r0> r0_stream("r0_stream");
    stream<ACT_g1> g1_stream("g1_stream");
    stream<ACT_r1> r1_stream("r1_stream");
    stream<ACT_g2> g2_stream("g2_stream");

    array_to_stream(INPUT_ARRAY, input_stream);
    Gemm_0(input_stream, g0_stream);
    Relu_0(g0_stream, r0_stream);
    Gemm_1(r0_stream, g1_stream);
    Relu_1(g1_stream, r1_stream);
    Gemm_2(r1_stream, g2_stream);
    stream_to_array(OUTPUT_ARRAY, g2_stream);
}
