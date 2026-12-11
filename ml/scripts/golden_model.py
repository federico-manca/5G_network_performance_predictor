"""Bit-exact Python model of the HLS accelerator (hls/top.cpp + QONNX2MDC layers).

Usage:
  python golden_model.py <hls_dir> x0 ... x6        standardized features -> result + Q16.16 word
  python golden_model.py <hls_dir> --row N <csv>    raw dataset row, standardized with <hls_dir>/scaler.json
  python golden_model.py <hls_dir> --eval <csv>     MAE of the bit-exact model over the whole dataset

Types come from <hls_dir>/my_types.h and <hls_dir>/<layer>/my_types_<layer>.h.
float64 is exact here: every ap_fixed in the chain is <= 38 bits and scaling is by powers of two.
"""
import json
import re
import sys
from pathlib import Path

import numpy as np

TYPEDEF = re.compile(r"typedef\s+ap_fixed<\s*(\d+)\s*,\s*(-?\d+)\s*(?:,\s*(\w+))?\s*(?:,\s*(\w+))?\s*>\s*(\w+)\s*;")


def types(path):
    return {m[4]: (int(m[0]), int(m[1]), m[2] or "AP_TRN", m[3] or "AP_WRAP")
            for m in TYPEDEF.findall(Path(path).read_text())}


def q(x, t):
    """Cast to ap_fixed<W,I,Q,O> (Q: AP_TRN|AP_RND|AP_RND_CONV, O: AP_SAT|AP_WRAP)."""
    w, i, mode, ovf = t
    s = np.asarray(x, dtype=np.float64) * 2.0 ** (w - i)
    v = {"AP_TRN": np.floor, "AP_RND": lambda a: np.floor(a + 0.5), "AP_RND_CONV": np.round}[mode](s)
    lo, hi = -(2.0 ** (w - 1)), 2.0 ** (w - 1) - 1
    v = np.clip(v, lo, hi) if ovf == "AP_SAT" else (v - lo) % 2.0 ** w + lo
    return v / 2.0 ** (w - i)


def gemm_params(layer_dir, name):
    text = (layer_dir / f"parameters_{name}.h").read_text()

    def arr(key):
        body = re.search(rf"#define {key}_{name}\s+(\{{.*?\}})\s*$", text, re.S | re.M).group(1)
        return np.array([float(s) for s in re.findall(r"-?\d+\.?\d*(?:e-?\d+)?", body)])

    bias = arr("BIAS")
    return arr("WEIGHT").reshape(-1, len(bias)), bias


class Accelerator:
    def __init__(self, hls_dir):
        self.dir = Path(hls_dir)
        top = types(self.dir / "my_types.h")
        self.t_in, self.t_out = top["ACT_in"], top["ACT_mac"]
        self.layers = []
        n = 0
        while (self.dir / f"Gemm_{n}").is_dir():
            d = self.dir / f"Gemm_{n}"
            t = types(d / f"my_types_Gemm_{n}.h")
            w, b = gemm_params(d, f"Gemm_{n}")
            self.layers.append(("gemm", w, b, t["ACT_mac"], t[f"ACT_g{n}"], t[f"COEFF_g{n}"]))
            r = self.dir / f"Relu_{n}"
            if r.is_dir():
                self.layers.append(("relu", types(r / f"my_types_Relu_{n}.h")[f"ACT_r{n}"]))
            n += 1

    def predict(self, x):
        """x: (batch, features) standardized floats -> (batch,) outputs as the SoC reads them."""
        x = q(np.atleast_2d(x), self.t_in)
        for kind, *p in self.layers:
            if kind == "gemm":
                w, b, t_mac, t_out, t_coeff = p
                w, acc = q(w, t_coeff), np.broadcast_to(q(q(b, t_coeff), t_mac), (len(x), len(b)))
                for i in range(w.shape[0]):  # Gemm_N.cpp: accumulate one input at a time
                    acc = q(acc + x[:, i:i + 1] * w[i], t_mac)
                x = q(acc, t_out)
            else:
                x = np.where(x > 0, q(x, p[0]), 0.0)
        return q(x[:, 0], self.t_out)

    def standardize(self, raw):
        s = json.loads((self.dir / "scaler.json").read_text())
        return (np.asarray(raw, dtype=np.float64) - s["mean"]) / s["scale"]


def to_word(v, t):
    return int(v * 2 ** (t[0] - t[1])) & (2 ** t[0] - 1)


def load_csv(path, acc):
    import pandas as pd
    feats = json.loads((acc.dir / "scaler.json").read_text())["features"]
    df = pd.read_csv(path)
    return df[feats].to_numpy(np.float64), df["throughput_mbps"].to_numpy(np.float64)


if __name__ == "__main__":
    ROUND = ("AP_RND_CONV", "AP_SAT")
    assert q(2.5 / 2**8, (17, 9, *ROUND)) * 2**8 == 2 and q(3.5 / 2**8, (17, 9, *ROUND)) * 2**8 == 4
    assert q(1000, (17, 9, *ROUND)) == 256 - 2**-8                          # saturates
    assert q(2**15, (32, 16, "AP_TRN", "AP_WRAP")) == -(2**15)               # wraps
    assert to_word(-2**-16, (32, 16, *ROUND)) == 0xFFFFFFFF

    acc = Accelerator(sys.argv[1])
    args = sys.argv[2:]
    if args[:1] == ["--eval"]:
        X, y = load_csv(args[1], acc)
        p = acc.predict(acc.standardize(X))
        print(f"bit-exact accelerator over {len(y)} rows: MAE = {np.mean(np.abs(p - y)):.3f} Mbps")
    else:
        if args[:1] == ["--row"]:
            X, y = load_csv(args[2], acc)
            r = int(args[1])
            x = acc.standardize(X[r])
            print(f"row {r}: raw {X[r].tolist()}  target {y[r]:.3f} Mbps")
        else:
            x = np.array([float(a) for a in args])
        xq = q(x, acc.t_in)
        print("inputs Q16.16:", " ".join(f"0x{to_word(v, acc.t_in):08x}" for v in xq))
        y = acc.predict(x)[0]
        print(f"result = {y:.6f}  word = 0x{to_word(y, acc.t_out):08x}")
