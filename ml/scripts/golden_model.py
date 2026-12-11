"""Bit-exact Python model of the QONNX2MDC HLS accelerator (Gemm/Relu chain in top.cpp).

Usage: python golden_model.py <hls_dir> [x0 x1 ... x8]
  hls_dir: folder with parameters_Gemm_{0,1,2}.h (e.g. ml/results)
  x*:      input features as floats (already standardized). Default: firmware test
           vector main_pred.c writes, raw integers i -> Q16.16 value i / 2**16.
Prints the result as float and as the raw Q16.16 word the SoC reads at RESULT (0x40).
"""
import math
import re
import sys
from fractions import Fraction
from pathlib import Path

# ap_fixed<W, I> types from my_types*.h
ACT_MAC = (32, 16)   # accumulators, top input/output
ACT_RELU = (16, 8)   # Relu_0 / Relu_1 outputs


def q(x, wi):
    """ap_fixed<W,I,AP_RND,AP_SAT>: round half toward +inf, saturate."""
    w, i = wi
    f = w - i
    v = math.floor(x * 2**f + Fraction(1, 2))
    v = max(-(2 ** (w - 1)), min(2 ** (w - 1) - 1, v))
    return Fraction(v, 2**f)


def load(hls_dir, n):
    text = (Path(hls_dir) / f"parameters_Gemm_{n}.h").read_text()

    def nums(name):
        body = re.search(rf"#define {name}\s+(\{{.*?\}})\s*$", text, re.S | re.M).group(1)
        return [Fraction(s) for s in re.findall(r"-?\d+\.?\d*(?:e-?\d+)?", body)]

    bias = nums(f"BIAS_Gemm_{n}")
    flat = nums(f"WEIGHT_Gemm_{n}")
    out = len(bias)
    return [flat[r * out:(r + 1) * out] for r in range(len(flat) // out)], bias


def gemm(x, weight, bias):
    # Gemm_N.cpp: out_val[j] = bias[j]; out_val[j] += weight[i][j] * x[i], quantized each step
    acc = [q(b, ACT_MAC) for b in bias]
    for xi, row in zip(x, weight):
        for j, wij in enumerate(row):
            acc[j] = q(acc[j] + q(wij, ACT_MAC) * xi, ACT_MAC)
    return acc


def relu(x):
    return [q(v, ACT_RELU) if v > 0 else Fraction(0) for v in x]


def predict(hls_dir, features):
    x = [q(Fraction(v), ACT_MAC) for v in features]
    layers = [load(hls_dir, n) for n in range(3)]
    x = relu(gemm(x, *layers[0]))
    x = relu(gemm(x, *layers[1]))
    return gemm(x, *layers[2])[0]


def to_word(v):
    return int(v * 2**16) & 0xFFFFFFFF


if __name__ == "__main__":
    assert to_word(q(Fraction(-1, 2**16), ACT_MAC)) == 0xFFFFFFFF
    assert q(Fraction(3, 2**17), ACT_MAC) == Fraction(2, 2**16)       # tie rounds up
    assert q(Fraction(-3, 2**17), ACT_MAC) == Fraction(-1, 2**16)     # tie toward +inf
    assert q(Fraction(1000), ACT_RELU) == Fraction(2**15 - 1, 2**8)   # saturates

    hls_dir = sys.argv[1]
    feats = [float(a) for a in sys.argv[2:]] or [i / 2**16 for i in range(9)]
    y = predict(hls_dir, feats)
    print(f"result = {float(y):.6f}  word = 0x{to_word(y):08x}")
