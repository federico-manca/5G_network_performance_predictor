# 5G Network Performance Predictor

[![CI](https://github.com/federico-manca/5G_network_performance_predictor/actions/workflows/ci.yml/badge.svg)](https://github.com/federico-manca/5G_network_performance_predictor/actions/workflows/ci.yml)
[![License](https://img.shields.io/badge/license-Apache%202.0-blue.svg)](LICENSE)

This project predicts per-UE 5G downlink throughput from cell and link parameters. It covers the full path from simulation to silicon:
ns-3 5G-LENA simulation → dataset → 8-bit quantized MLP → HLS accelerator → custom RV32I RISC-V SoC, verified bit-exact in CI.

```mermaid
flowchart LR
    A["ns-3 + 5G-LENA<br/>myexample.cc"] -->|ns3_caller.py| B[("dataset.csv<br/>1023 runs")]
    B --> C["QKeras MLP<br/>7-200-200-1, int8"]
    C -->|QONNX| D[QONNX2MDC]
    D --> E["Vitis HLS<br/>hls/"]
    E -->|Verilog| F["RV32I SoC<br/>riscv_soc/"]
    C -.->|golden_model.py| G["bit-exact<br/>numpy model"]
    G -.->|expected results| F
```

## Results

All figures come from the CI run on every push: Verilator simulation of the full SoC running `riscv_soc/riscv/firmware/main_pred.c`.

| | |
|---|---|
| Accelerator latency, mean over 1023 rows (incl. MMIO writes and polling) | **2,362 cycles** (23.6 µs at 100 MHz) |
| Same network in software on the RV32I core (no M extension) | 2,633,930 cycles |
| Speedup | **~1,100x** |
| Accelerator vs. golden model | bit-exact on all 1023 rows |
| Prediction error, held-out test split (QKeras) | MAE 4.30 Mbps (mean-predictor baseline: 27.5 Mbps) |
| Prediction error of the hardware, all 1023 rows (train + test) | MAE 2.04 Mbps |

Vitis HLS 2022.2 estimate for the accelerator, Kria KV260 part (`xck26-sfvc784-2LV-c`) at 100 MHz: 2,224 cycles, 20 BRAM, 161 DSP, 5.2k FF, 8.9k LUT (under 13% of the device).

The speedup is against a non-pipelined core without a hardware multiplier, so it is an upper bound: an RV32IM core would narrow it.

## Quickstart

Requirements: `riscv64-unknown-elf-gcc`, Verilator 5.050 or newer (the Ubuntu 24.04 package, 5.020, segfaults; [OSS CAD Suite](https://github.com/YosysHQ/oss-cad-suite-build) works), Python 3 with numpy and pandas.

```bash
git clone --recurse-submodules https://github.com/federico-manca/5G_network_performance_predictor.git
cd 5G_network_performance_predictor
python3 ml/scripts/golden_model.py hls --eval dataset.csv   # bit-exact model of the accelerator
make -C riscv_soc/riscv sim                                  # firmware + RTL simulation, ~15 s
```

The simulation prints cycle markers and ends with `PASS: debug_result = 0x0050d9c0` (row 0: 80.85 Mbps predicted, 78.71 Mbps measured).

## How it works

**Dataset.** `ns3_files/myexample.cc` simulates one gNB serving 1 to 10 UEs with one UDP downlink flow each (1 Gbps offered, which saturates the cell), for 1 s. `ml/scripts/ns3_caller.py` sweeps the parameters at random and appends one row per run to `dataset.csv`:

| Feature | Range |
|---|---|
| `ue_count` | 1 – 10 |
| `ue_distance_m` | 20 – 200 m |
| `tx_power_dbm` | 20 – 35 dBm |
| `frequency_hz` | 3.5, 3.7, 28 GHz |
| `bandwidth_hz` | 20, 50, 100 MHz |
| `numerology` | 0, 1, 2 |
| `shadowing` | on / off |

The target is `throughput_mbps`, the mean per-UE downlink throughput. `delay_ms` and `packet_loss_percent` are also recorded, but they are not used as inputs because they are outcomes of the same run.

**Model.** `ml/scripts/model.ipynb` standardizes the 7 features (`hls/scaler.json`), trains a QKeras MLP (7 → 200 → 200 → 1, ReLU, 8-bit weights) and exports it to QONNX.

**Accelerator.** [QONNX2MDC](https://github.com/mdc-suite/qonnx2mdc) turns the QONNX graph into one HLS streaming function per layer (`hls/Gemm_*`, `hls/Relu_*`). `hls/top.cpp` chains them in a DATAFLOW region with an `ap_memory` input and an `ap_ctrl_hs` handshake. The two 200-wide layers compute 20 multiply-accumulates per cycle (`set unroll` in `hls/run_hls.tcl`).

**SoC.** The [`riscv_soc`](https://github.com/federico-manca/riscv_accel) submodule holds a single-cycle RV32I core with the accelerator as a memory-mapped peripheral at `0x4000_0000`. The firmware runs the accelerator on every dataset row, checks each result against the golden model, and runs the same network in bit-exact fixed-point C on the CPU for comparison.

**Verification.** `ml/scripts/golden_model.py` reproduces the accelerator's fixed-point arithmetic exactly, reading the types and weights from `hls/`. CI checks that:

- the firmware's weights (`weights.h`) and dataset rows (`dataset_rows.h`) are regenerated from `hls/` without differences;
- the SoC output matches the golden model on all 1023 rows;
- hardware and software agree on row 0.

## Regenerating everything

| Step | Command | Tools |
|---|---|---|
| Dataset | copy `ns3_files/myexample.cc` into ns-3 with the `CMakeLists.txt` entry, then `python3 ml/scripts/ns3_caller.py` | ns-3-dev + 5G-LENA (`contrib/nr`) |
| Training + QONNX export | run `ml/scripts/model.ipynb` | TensorFlow 2.13, QKeras, QONNX |
| HLS layers | `python qonnx2mdc.py model.onnx <outdir>`, copy the layers to `hls/` | [QONNX2MDC](https://github.com/mdc-suite/qonnx2mdc) |
| RTL | `cd hls && vitis_hls -f run_hls.tcl`, copy `hls_build/solution1/syn/verilog/*` to `riscv_soc/riscv/rtl/hls_ip/` | Vitis HLS 2022.2 |
| Firmware headers | `python3 ml/scripts/export_c_weights.py hls > riscv_soc/riscv/firmware/weights.h`<br/>`python3 ml/scripts/golden_model.py hls --c-rows dataset.csv > riscv_soc/riscv/firmware/dataset_rows.h` | Python 3 |

## Repository structure

```text
.
├── dataset.csv              ns-3 dataset (1023 runs)
├── ns3_files/               ns-3 scenario and its CMake entry
├── ml/scripts/
│   ├── ns3_caller.py        parameter sweep -> dataset.csv
│   ├── model.ipynb          training, quantization, QONNX export
│   ├── golden_model.py      bit-exact numpy model of the accelerator
│   └── export_c_weights.py  int8 weights for the software baseline
├── hls/                     QONNX2MDC layers, top.cpp, run_hls.tcl, scaler.json
├── riscv_soc/               submodule: RV32I SoC, wrapper, firmware, testbench
└── .github/workflows/ci.yml
```

## Limitations

- Simulation only: the design has not yet been run on an FPGA board.
- The dataset is small and simple: one cell, 1-second runs, 1023 samples.
- The CPU is single-cycle without the M extension, so the speedup is optimistic (see above).
- The Yosys synthesis flow in `riscv_soc` stops at `peripheral_interconnect.sv`.

## Authors

- Federico Manca, PhD candidate, University of Cagliari
- Sheharyar Ahmed, MSc student, Politecnico di Torino

## License

Apache License 2.0, see [LICENSE](LICENSE).
