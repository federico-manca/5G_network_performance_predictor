# 5G Network ML Accelerator

> End-to-end hardware/software co-design project for predicting 5G network performance using Machine Learning and accelerating inference on an FPGA integrated into a custom RISC-V SoC.

## Overview

Modern 5G and future 6G networks generate massive amounts of telemetry data that can be exploited to optimize network operation. This project investigates the use of Machine Learning to predict network performance from network Key Performance Indicators (KPIs), followed by the deployment of the trained model as an FPGA accelerator integrated into a custom RISC-V System-on-Chip.

The project combines:

- Telecommunications
- Machine Learning
- FPGA Design
- High-Level Synthesis
- Embedded Systems
- Hardware/Software Co-Design

---

## Objectives

The main goals of this project are to:

- Simulate realistic 5G network scenarios using **ns-3**.
- Generate a dataset containing network KPIs under different operating conditions.
- Train and compare multiple Machine Learning models.
- Select and quantize the best-performing model.
- Generate an FPGA accelerator using **QONNX2MDC**.
- Integrate the accelerator into a simple, custom RISC-V SoC.
- Benchmark software and hardware inference performance.

---

## Notes

# Cloning the Repository

This project uses Git submodules. Clone it with:

```bash
git clone --recurse-submodules https://github.com/<your-user>/5G-Network-ML-Accelerator.git
```

If you have already cloned the repository:

```bash
git submodule update --init --recursive
```

## Project Workflow

```text
                 ns-3 Simulation
                        │
                        ▼
             Synthetic Dataset Generation
                        │
                        ▼
                Data Preprocessing
                        │
                        ▼
              Machine Learning Training
                        │
                        ▼
                 Model Evaluation
                        │
                        ▼
              Quantization (QONNX)
                        │
                        ▼
       FPGA Accelerator Generation
               (QONNX2MDC)
                        │
                        ▼
      Integration into RISC-V SoC
                        │
                        ▼
           Embedded Inference
                        │
                        ▼
          Performance Evaluation
```

---

# Development Roadmap

## Phase 1 – Background Study

Before starting the implementation, review the following topics.

### Telecommunications

- 5G Architecture
- Radio Access Network (RAN)
- 5G Core
- Quality of Service (QoS)
- Network KPIs
- Congestion Management
- Scheduling Algorithms

### Machine Learning

- Classification
- Regression
- Feature Engineering
- Model Evaluation
- Quantization
- ONNX
- QONNX

### FPGA Design

- FPGA Architecture
- High-Level Synthesis
- Hardware Accelerators
- Fixed-Point Arithmetic

### Embedded Systems

- RISC-V ISA
- APB Bus
- Memory-Mapped Peripherals
- Bare-Metal Programming

---

## Phase 2 – Dataset Generation

Generate synthetic datasets using **ns-3** by simulating different 5G network conditions.

Example simulation parameters:

- Number of users
- User mobility
- Traffic load
- Channel conditions
- Scheduling policy
- Cell bandwidth

Extract relevant KPIs, including:

- Number of Users
- Throughput
- Latency
- Packet Loss
- Jitter
- SINR
- CQI
- Resource Block Utilization
- Cell Load

Store all collected data in CSV format.

---

## Phase 3 – Data Exploration

Perform the following preprocessing tasks:

- Data Cleaning
- Normalization
- Feature Engineering
- Correlation Analysis
- Outlier Detection

Generate visualizations such as:

- Histograms
- Scatter Plots
- Correlation Matrix
- Feature Importance

---

## Phase 4 – Machine Learning

Train and compare multiple Machine Learning models.

Candidate models:

- Multi-Layer Perceptron
- CNN

Evaluate using:

### Classification

- Accuracy
- Precision
- Recall
- F1-score

### Regression

- Mean Absolute Error (MAE)
- Root Mean Square Error (RMSE)
- R² Score

---

## Phase 5 – Model Optimization

Select the most suitable model by considering:

- Prediction Accuracy
- Computational Complexity
- FPGA Suitability

Export the selected model to ONNX.

Convert the model into QONNX.

Apply quantization using different precisions, such as:

- INT8
- INT4
- Mixed Precision

---

## Phase 6 – FPGA Accelerator Generation

Generate a hardware accelerator using **QONNX2MDC**.

Workflow:

```text
PyTorch
   │
   ▼
 ONNX
   │
   ▼
QONNX
   │
   ▼
QONNX2MDC
   │
   ▼
Vitis HLS
   │
   ▼
 RTL
   │
   ▼
Bitstream
```

Evaluate:

- Resource Utilization
- Latency
- Throughput
- Maximum Clock Frequency

---

## Phase 7 – RISC-V SoC Integration

Integrate the generated accelerator into a custom RISC-V System-on-Chip.

The accelerator will be exposed as a memory-mapped peripheral, allowing software running on the processor to:

- Load network features
- Configure the accelerator
- Start inference
- Read prediction results
- Compare hardware and software outputs

---

## Phase 8 – Performance Evaluation

Benchmark the complete system.

### Software Implementation

Measure:

- Execution Time
- CPU Utilization

### Hardware Accelerator

Measure:

- Inference Latency
- FPGA Resource Utilization
- Maximum Operating Frequency

Compare:

- Speedup
- Prediction Accuracy
- Resource Efficiency
- Performance per Watt

---

## Current Results 


### Implementation

- Functioning ns-3 script with simple 1-gnb-more-ues grid like implementation (myexample.cc).
- Results are exported and saved in a dataset file though a simple, repetitive python scripts (ns3_caller.py).
- The dataset is imported with pandas, preprocessing is applied with scikit-learn, the MLP is implemented and trained with QKeras. For now, 8-bit precision is used.
- The model is exported to QONNX and then compiled with QONNX2MDC.
- The QONNX2MDC modules are manually instantiated into a Vitis HLS top module (top.cpp) and synthetized. The interface is minimal, as the wrapper is manually implemented in SV.
- A simple R32I RISCV SoC, with direct access to dmem and imem, access through a basic combinatorial interconnect to access the Memory Mapped peripheral. The HLS IP RTL files are wrapped with the accelerator_wrapper.sv file.
- The architecture is simulated with Verilator.
- Synthesis can be carried out with Yosis: it's not a spoiler that the critical path is bad.


---

# Repository Structure

```text
5G-Network-ML-Accelerator/

├── docs/
│   ├── architecture.md
│   ├── report.pdf
│   └── figures/
│
├── ns3/
│   ├── simulations/
│   ├── scripts/
│   └── datasets/
│
├── preprocessing/
│   ├── cleaning.py
│   ├── feature_engineering.py
│   └── visualization.py
│
├── ml/
│   ├── train.py
│   ├── evaluate.py
│   ├── export_onnx.py
│   ├── models/
│   └── checkpoints/
│
├── qonnx/
│   ├── quantization/
│   └── model.qonnx
│
├── accelerator/
│   ├── qonnx2mdc/
│   ├── hls/
│   ├── rtl/
│   └── synthesis_reports/
│
├── riscv_soc/
│   ├── cpu/
│   ├── bus/
│   ├── peripherals/
│   ├── firmware/
│   └── testbench/
│
├── benchmarks/
│
├── results/
│
└── README.md
```

---

# NS-3 Notes

Create nodes
→ connect them
→ install IPv4/UDP
→ assign addresses
→ install server and client
→ schedule their start times
→ execute the event-driven simulation

Possible parameters for Dataset Creation:

   Inputs:
   UE distance
   number of UEs
   traffic offered
   bandwidth
   numerology
   SINR

   Target:
   UE downlink throughput

   Possible Feature, Target:

      X =
   [
      distance,
      speed,
      RSRP,
      SINR,
      CQI,
      MCS,
      number_of_UEs,
      offered_load,
      PRB_utilization
   ]

   y =
      throughput

# Future Extensions

Possible improvements include:

- Reinforcement Learning for dynamic network optimization
- Integration with Open5GS
- Integration with OpenAirInterface
- Multi-cell network simulations
- DMA-based accelerator interface

---

# Expected Outcomes

By the end of the project, the repository will provide:

- A realistic synthetic 5G network dataset generated with ns-3
- Multiple trained Machine Learning models for network performance prediction
- A quantized neural network suitable for FPGA deployment
- An FPGA accelerator automatically generated through QONNX2MDC
- A custom RISC-V SoC capable of executing hardware-accelerated inference
- A comparison between CPU-only and FPGA-accelerated execution

---

# Authors 

Federico Manca, PhD Candidate, Unica
Sheharyar Ahmed, Master Student, PoliTo


# License

This project is released under the Apache License.
