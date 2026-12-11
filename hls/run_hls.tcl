# Synthesize the predictor accelerator (Vitis HLS 2022.2).
# Run from this folder: vitis_hls -f run_hls.tcl
# RTL lands in hls_build/solution1/syn/verilog (copy it to riscv_soc/riscv/rtl/hls_ip).

set layers {Gemm_0 Relu_0 Gemm_1 Relu_1 Gemm_2}

open_project -reset hls_build
set_top top_vg

add_files top.cpp -cflags "-I."
foreach l $layers {
    add_files $l/$l.cpp -cflags "-I. -I$l"
}

open_solution -reset solution1
set_part {xck26-sfvc784-2LV-c}
create_clock -period 10 -name default

config_compile -enable_auto_rewind=0
config_schedule -enable_dsp_full_reg=1

csynth_design
close_project
exit
