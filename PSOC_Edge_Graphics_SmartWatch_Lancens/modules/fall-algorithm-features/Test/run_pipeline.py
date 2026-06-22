#!/usr/bin/env python3
"""
run_pipeline.py - validate fall_pipeline against evaluation_file.csv

Compiles the C pipeline as a shared library, then feeds every sample from
evaluation_file.csv through fall_pipeline_step() and reports event-level
precision/recall/F1 against label.label.

Axis remapping note
-------------------
The evaluation CSV stores accelerometer data in the model's physical coordinate
frame (X, Y, Z).  The pipeline internally remaps raw sensor LSBs before passing
them to the model:
    datain[0] = s->ay * scale   (model X  = sensor ay)
    datain[1] = s->ax * scale   (model Y  = sensor ax)
    datain[2] = -s->az * scale  (model Z  = -sensor az)

To feed CSV values through the pipeline unchanged we invert that mapping:
    imu.ax = CSV_Y / ACC_LSB_TO_G   → pipeline produces datain[1] = CSV_Y  (model Y)
    imu.ay = CSV_X / ACC_LSB_TO_G   → pipeline produces datain[0] = CSV_X  (model X)
    imu.az = -CSV_Z / ACC_LSB_TO_G  → pipeline produces datain[2] = CSV_Z  (model Z)

Run from anywhere:
    python Test/run_pipeline.py
"""

import ctypes
import os
import subprocess
import sys

import numpy as np
import pandas as pd

# ---------------------------------------------------------------------------
# Paths
# ---------------------------------------------------------------------------
REPO_ROOT    = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEST_DIR     = os.path.join(REPO_ROOT, "Test")
LIB_MODEL    = os.path.join(TEST_DIR, "libmodel_hia.dylib")
LIB_MOVEMENT = os.path.join(TEST_DIR, "libmovement_hia.dylib")
LIB_PATH     = os.path.join(TEST_DIR, "libfall_pipeline.dylib")
DATA_PATH    = os.path.join(TEST_DIR, "evaluation_file.csv")
LABEL_PATH   = os.path.join(TEST_DIR, "label.label")

ACC_LSB_TO_G = 0.000122   # 4 g range (confirmed by firmware team)

FALL_EVENT_NONE     = 0
FALL_EVENT_DETECTED = 1

# Event-matching tolerances (same as evaluation.py)
GATE_LEAD  = 1.0   # allow detection up to 1 s before label start
GATE_LAG   = 8.5   # allow detection up to 8.5 s after label end


# ---------------------------------------------------------------------------
# ctypes struct — mirrors imu_sample_t (ax/ay/az int16 + 2-byte implicit pad + ts uint32)
# ---------------------------------------------------------------------------
class ImuSample(ctypes.Structure):
    _fields_ = [
        ("ax", ctypes.c_int16),
        ("ay", ctypes.c_int16),
        ("az", ctypes.c_int16),
        ("ts", ctypes.c_uint32),   # ctypes inserts 2-byte pad automatically (C alignment)
    ]


# ---------------------------------------------------------------------------
# Compile
# ---------------------------------------------------------------------------
def _run(cmd, label):
    result = subprocess.run(cmd, cwd=REPO_ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        print(f"{label} failed:\n{result.stderr}")
        sys.exit(1)
    print(f"  OK  {label}")


def compile_lib():
    """
    Model.c and Movement.c both define the same ImagiNet Vec3 helper functions
    as non-static globals. Linking them into a single shared library causes
    duplicate-symbol errors. Compile each into its own dylib (mirroring how the
    original evaluation.py used separate DLLs), then link the pipeline against
    both. The -rpath flag lets the dynamic linker find the dependencies at the
    same directory as libfall_pipeline.dylib at runtime.
    """
    print("Compiling pipeline libraries...")
    _run(
        ["gcc", "-O3", "-shared", "-fPIC", "-Iinclude",
         "src/Model.c", "-lm", "-o", "Test/libmodel_hia.dylib"],
        "libmodel_hia",
    )
    _run(
        ["gcc", "-O3", "-shared", "-fPIC", "-Iinclude",
         "src/Movement.c", "-lm", "-o", "Test/libmovement_hia.dylib"],
        "libmovement_hia",
    )
    _run(
        ["gcc", "-O3", "-shared", "-fPIC", "-Iinclude",
         "src/fall_pipeline.c", "src/Gate.c", "src/Snapshot.c", "src/data_logger.c",
         "-LTest", "-lmodel_hia", "-lmovement_hia", "-lm",
         "-Wl,-rpath,@loader_path",
         "-o", "Test/libfall_pipeline.dylib"],
        "libfall_pipeline",
    )


def load_lib():
    # Load dependencies first so the dynamic linker can resolve them
    ctypes.CDLL(LIB_MODEL)
    ctypes.CDLL(LIB_MOVEMENT)
    lib = ctypes.CDLL(LIB_PATH)
    lib.fall_pipeline_init.argtypes = []
    lib.fall_pipeline_init.restype  = None
    lib.fall_pipeline_step.argtypes = [ctypes.POINTER(ImuSample)]
    lib.fall_pipeline_step.restype  = ctypes.c_int
    return lib


# ---------------------------------------------------------------------------
# Label parsing
# ---------------------------------------------------------------------------
def parse_labels(path):
    df = pd.read_csv(path)
    events = []
    for _, row in df.iterrows():
        try:
            start  = float(row["Time(Seconds)"])
            length = float(row["Length(Seconds)"])
            label  = str(row["Label(string)"]).strip().lower()
            if label.startswith("fall"):
                events.append((start, start + length))
        except Exception:
            continue
    return events


# ---------------------------------------------------------------------------
# Event matching
# ---------------------------------------------------------------------------
def match_events(label_events, detected_times):
    """
    A detection at time t counts as TP for a label (ls, le) if:
        ls - GATE_LEAD  <=  t  <=  le + GATE_LAG
    Each label can only be matched once (first qualifying detection wins).
    """
    matched_det = set()
    TP = 0
    for ls, le in label_events:
        window_start = ls - GATE_LEAD
        window_end   = le + GATE_LAG
        for p_idx, t in enumerate(detected_times):
            if window_start <= t <= window_end:
                TP += 1
                matched_det.add(p_idx)
                break
    FN = len(label_events) - TP
    FP = len(detected_times) - len(matched_det)
    return TP, FP, FN, matched_det


# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
def run():
    if not all(os.path.exists(p) for p in [LIB_MODEL, LIB_MOVEMENT, LIB_PATH]):
        compile_lib()

    lib = load_lib()

    print("Loading evaluation data...")
    df     = pd.read_csv(DATA_PATH)
    times  = df["Time (seconds)"].values.astype(np.float64)
    accel  = df[["X", "Y", "Z"]].values.astype(np.float64)
    n      = len(times)
    print(f"  {n:,} samples  |  {times[-1]:.1f} s duration")

    label_events = parse_labels(LABEL_PATH)
    print(f"  {len(label_events)} labeled fall events")

    lib.fall_pipeline_init()

    detected_times = []
    sample = ImuSample()

    print("Running pipeline...")
    report_every = max(1, n // 10)

    for i in range(n):
        csv_x, csv_y, csv_z = accel[i, 0], accel[i, 1], accel[i, 2]

        # Inverse axis remap so the pipeline feeds the model the original CSV axes
        sample.ax = int(np.clip(round(csv_y / ACC_LSB_TO_G), -32768, 32767))
        sample.ay = int(np.clip(round(csv_x / ACC_LSB_TO_G), -32768, 32767))
        sample.az = int(np.clip(round(-csv_z / ACC_LSB_TO_G), -32768, 32767))
        sample.ts = int(times[i] * 1000) & 0xFFFFFFFF   # seconds → ms (uint32)

        ret = lib.fall_pipeline_step(ctypes.byref(sample))
        if ret == FALL_EVENT_DETECTED:
            detected_times.append(times[i])

        if (i + 1) % report_every == 0:
            pct = 100 * (i + 1) / n
            print(f"  {pct:3.0f}%  —  {i+1:,}/{n:,} samples  |  {len(detected_times)} detections so far")

    print(f"\nDetected {len(detected_times)} fall event(s)")

    TP, FP, FN, matched_det = match_events(label_events, detected_times)
    precision = TP / (TP + FP)  if (TP + FP) > 0 else 0.0
    recall    = TP / (TP + FN)  if (TP + FN) > 0 else 0.0
    f1        = 2 * precision * recall / (precision + recall) if (precision + recall) > 0 else 0.0

    print("\n=== Event-level evaluation ===")
    print(f"Label events : {len(label_events)}")
    print(f"Detections   : {len(detected_times)}")
    print(f"TP : {TP}")
    print(f"FP : {FP}")
    print(f"FN : {FN}")
    print(f"Precision : {precision:.4f}")
    print(f"Recall    : {recall:.4f}")
    print(f"F1        : {f1:.4f}")

    # Save outputs
    base = os.path.join(TEST_DIR, "evaluation_file")

    det_df = pd.DataFrame({"time_s": detected_times,
                           "matched": [i in matched_det for i in range(len(detected_times))]})
    det_df.to_csv(base + "_detected_events.csv", index=False)

    fp_times = [detected_times[i] for i in range(len(detected_times)) if i not in matched_det]
    pd.DataFrame({"time_s": fp_times}).to_csv(base + "_event_false_positives.csv", index=False)

    fn_labels = []
    matched_labels = set()
    for l_idx, (ls, le) in enumerate(label_events):
        window_start = ls - GATE_LEAD
        window_end   = le + GATE_LAG
        hit = any(window_start <= t <= window_end for t in detected_times)
        if not hit:
            fn_labels.append({"label_start": ls, "label_end": le})
    pd.DataFrame(fn_labels).to_csv(base + "_event_false_negatives.csv", index=False)

    pd.DataFrame([{
        "TP": TP, "FP": FP, "FN": FN,
        "precision": precision, "recall": recall, "f1": f1,
        "n_label": len(label_events), "n_detected": len(detected_times),
    }]).to_csv(base + "_event_metrics.csv", index=False)

    print(f"\nSaved outputs to {TEST_DIR}/evaluation_file_*.csv")


if __name__ == "__main__":
    run()
