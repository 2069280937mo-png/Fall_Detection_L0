#!/usr/bin/env python3
"""
evaluation_final.py

Matches the C API you provided:

MODEL_HIA_init()
int MODEL_HIA_enqueue(const float datain[3], const float datain_time[2])
int MODEL_HIA_dequeue(float dataout[2], float dataout_time[2])
MODEL_HIA_finalize()

MOVEMENT_HIA_init()
int MOVEMENT_HIA_enqueue(const float datain[3], const float datain_time[2])
int MOVEMENT_HIA_dequeue(float dataout[13], float dataout_time[2])
MOVEMENT_HIA_finalize()

void gate(const float input[13], const float confidence[2], float output[2])

Outputs:
 - <data>_gate_output.csv  (per-sample gate output aligned to original timestamps)
 - <data>_detailed_predictions.csv
 - <data>_false_positives.csv
 - <data>_false_negatives.csv
 - prints confusion matrix & classification report (if sklearn installed)

 python evaluation.py --data G:\Wode\Evaluation\test_file\evaluation_file.csv --labels G:\Wode\Evaluation\test_file\label.label --model G:\Wode\Evaluation\AUG_MIR_Model.dll --movement G:\Wode\Evaluation\Movement.dll --gate G:\Wode\Evaluation\gate.dll
"""

import os
import argparse
import ctypes
from pathlib import Path
import numpy as np
import pandas as pd
from math import isfinite
from sklearn.metrics import confusion_matrix, classification_report

IPWIN_RET_SUCCESS = 0

# -----------------------------
# load libs & setup ctypes
# -----------------------------
def load_lib(path):
    if not os.path.exists(path):
        raise FileNotFoundError(path)
    return ctypes.CDLL(path)

def setup_ctypes(model_lib, movement_lib, gate_lib):
    # MODEL
    model_lib.MODEL_HIA_init.argtypes = []
    model_lib.MODEL_HIA_init.restype = None

    model_lib.MODEL_HIA_enqueue.argtypes = [
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(3,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,))
    ]
    model_lib.MODEL_HIA_enqueue.restype = ctypes.c_int

    model_lib.MODEL_HIA_dequeue.argtypes = [
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,))
    ]
    model_lib.MODEL_HIA_dequeue.restype = ctypes.c_int

    model_lib.MODEL_HIA_finalize.argtypes = []
    model_lib.MODEL_HIA_finalize.restype = None

    # MOVEMENT
    movement_lib.MOVEMENT_HIA_init.argtypes = []
    movement_lib.MOVEMENT_HIA_init.restype = None

    movement_lib.MOVEMENT_HIA_enqueue.argtypes = [
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(3,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,))
    ]
    movement_lib.MOVEMENT_HIA_enqueue.restype = ctypes.c_int

    movement_lib.MOVEMENT_HIA_dequeue.argtypes = [
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(13,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,))
    ]
    movement_lib.MOVEMENT_HIA_dequeue.restype = ctypes.c_int

    movement_lib.MOVEMENT_HIA_finalize.argtypes = []
    movement_lib.MOVEMENT_HIA_finalize.restype = None

    # GATE
    gate_lib.gate.argtypes = [
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(13,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,)),
        np.ctypeslib.ndpointer(dtype=np.float32, flags="C_CONTIGUOUS", shape=(2,))
    ]
    gate_lib.gate.restype = None

# -----------------------------
# low-level wrappers
# -----------------------------
def model_enqueue(model_lib, x, y, z, t):
    arr = np.array([x, y, z], dtype=np.float32)
    tarr = np.array([t, t], dtype=np.float32)
    return int(model_lib.MODEL_HIA_enqueue(arr, tarr))

def model_dequeue(model_lib):
    out = np.zeros(2, dtype=np.float32)
    out_time = np.zeros(2, dtype=np.float32)
    ret = int(model_lib.MODEL_HIA_dequeue(out, out_time))
    return ret, out.copy(), out_time.copy()

def movement_enqueue(movement_lib, x, y, z, t):
    arr = np.array([x, y, z], dtype=np.float32)
    tarr = np.array([t, t], dtype=np.float32)
    return int(movement_lib.MOVEMENT_HIA_enqueue(arr, tarr))

def movement_dequeue(movement_lib):
    out = np.zeros(13, dtype=np.float32)
    out_time = np.zeros(2, dtype=np.float32)
    ret = int(movement_lib.MOVEMENT_HIA_dequeue(out, out_time))
    return ret, out.copy(), out_time.copy()

def gate_call(gate_lib, movement13, conf2):
    out = np.zeros(2, dtype=np.float32)
    gate_lib.gate(movement13.astype(np.float32), conf2.astype(np.float32), out)
    return out.copy()

# -------------------------
# file parsers
# -------------------------
def parse_labels(label_path):
    """
    Parse your label CSV where lines look like:
    Time(Seconds),Length(Seconds),Label(string),Confidence(double),Comment(string)
    Example:
      10.5948998,0.077441,Fall,1,
    Returns list of (start, end) intervals (seconds) where Label indicates a fall.
    """
    events = []
    df = pd.read_csv(label_path)
    # support header presence or direct lines
    # expected columns as described; tolerant parsing:
    if {"Time(Seconds)","Length(Seconds)","Label(string)"}.issubset(set(df.columns)):
        time_col = "Time(Seconds)"
        length_col = "Length(Seconds)"
        label_col = "Label(string)"
    
    for _, row in df.iterrows():
        try:
            start = float(row[time_col])
            length = float(row[length_col]) if length_col in row and not pd.isna(row[length_col]) else 0.0
            label = str(row[label_col]).strip().lower()
            if label.startswith("fall") or label in ("1","true","true "):
                events.append((start, start + length))
        except Exception:
            continue
    return events

# -------------------------
# event extraction from gate stream
# -------------------------
def extract_predicted_events(times, gate_output):
    """
    times: numpy array of sample times (seconds)
    gate_binary: numpy array of 0/1 ints of same length
    min_duration: minimum event duration in seconds to be considered valid
    returns list of (start, end)
    """
    events = []
    start = None
    for i in range(len(gate_output)):
        val = int(gate_output[i])
        if val == 1 and start is None:
            start = float(times[i])
        elif val == 0 and start is not None:
            end = float(times[i-1])
            events.append((start, end))
            start = None
    if start is not None:
        events.append((start, float(times[-1])))
    return events

# -------------------------
# matching
# -------------------------
def match_events(label_events, gate_events, gate_start=1.0, gate_delay=8.5):
    """
    label_events: list of (s,e)
    gate_events: list of (s,e)
    gate_delay: allow predicted event to occur up to gate_delay AFTER GATE end
    Matching rule: predicted event matches GATE if it overlaps [gate_start, gate_end + gate_delay]
    Returns TP, FP, FN, matched_gate_indices list
    """
    TP = 0
    matched_pred = set()

    for l_idx, (ls, le) in enumerate(label_events):
        window_start = ls - gate_start
        window_end = le + gate_delay
        matched = False
        for g_idx, (gs, ge) in enumerate(gate_events):
            if not (ge < window_start or gs > window_end):
                matched = True
                TP += 1
                matched_pred.add(g_idx)
                break
        if not matched:
            pass

    FN = len(label_events) - TP
    FP = max(0, len(gate_events) - len(matched_pred))
    return int(TP), int(FP), int(FN), list(matched_pred)

# -----------------------------
# main validation routine
# -----------------------------
def run_validation(args):
    model_lib = load_lib(args.model)
    movement_lib = load_lib(args.movement)
    gate_lib = load_lib(args.gate)
    setup_ctypes(model_lib, movement_lib, gate_lib)

    # init libs if present
    if hasattr(model_lib, "MODEL_HIA_init"):
        model_lib.MODEL_HIA_init()
    if hasattr(movement_lib, "MOVEMENT_HIA_init"):
        movement_lib.MOVEMENT_HIA_init()

    df = pd.read_csv(args.data)
    if not {"Time (seconds)", "X", "Y", "Z"}.issubset(df.columns):
        raise ValueError("Input CSV must contain Time (seconds), X, Y, Z")
    times = df["Time (seconds)"].values.astype(float)
    accel = df[["X","Y","Z"]].values.astype(np.float32)
    n = len(times)

    # outputs
    gate_output = np.zeros(n, dtype=int)
    detailed = []

    # keep last known outputs (use zeros initially)
    last_model_conf = np.zeros(2, dtype=np.float32)
    last_model_time = np.array([0.0, 0.0], dtype=np.float32)
    last_movement_win = np.zeros(13, dtype=np.float32)
    last_movement_time = np.array([0.0, 0.0], dtype=np.float32)

    for i in range(n):
        x,y,z = float(accel[i,0]), float(accel[i,1]), float(accel[i,2])
        t = float(times[i])

        # enqueue both streams with the current sample
        model_enqueue(model_lib, x, y, z, t)
        movement_enqueue(movement_lib, x, y, z, t)

        # attempt to dequeue model result: if success, update last_model_conf/time
        try:
            ret_m, conf_out, conf_time = model_dequeue(model_lib)
            if ret_m == IPWIN_RET_SUCCESS:
                last_model_conf = conf_out
                last_model_time = conf_time
        except Exception:
            # be robust: ignore dequeue failures
            pass

        # attempt to dequeue movement result: if success, update last_mov_win/time
        try:
            ret_mov, mov_out, mov_time = movement_dequeue(movement_lib)
            if ret_mov == IPWIN_RET_SUCCESS:
                last_movement_win = mov_out
                last_movement_time = mov_time
        except Exception:
            pass

        # call gate using latest available movement window + latest model conf
        try:
            gate_out = gate_call(gate_lib, last_movement_win, last_model_conf)
            # gate_out[1] is fall prob / 1.0 for fall according to your gate
            decision = 1 if gate_out[1] >= 0.5 else 0
        except Exception:
            decision = 0
            gate_out = np.array([1.0, 0.0], dtype=np.float32)

        gate_output[i] = int(decision)

        # compute gate for this sample later; here just log details
        detailed.append({
            "index": i,
            "time": t,
            "conf0": float(last_model_conf[0]),
            "conf1": float(last_model_conf[1]),
            "mov_mean": float(np.mean(last_movement_win)),
            "mov_peak": float(np.max(np.abs(last_movement_win))),
            "gate_score0": float(gate_out[0]),
            "gate_score1": float(gate_out[1]),
            "decision": int(decision)
        })

    # finalize libs if there are finalize functions
    if hasattr(model_lib, "MODEL_HIA_finalize"):
        model_lib.MODEL_HIA_finalize()
    if hasattr(movement_lib, "MOVEMENT_HIA_finalize"):
        movement_lib.MOVEMENT_HIA_finalize()

    # save gate output aligned with original times
    out_gate_csv = os.path.splitext(args.data)[0] + "_gate_output.csv"
    pd.DataFrame({"Time (seconds)": times, "GateOutput": gate_output}).to_csv(out_gate_csv, index=False)
    print(f"Saved gate output to: {out_gate_csv}")

    # save detailed rows
    detailed_df = pd.DataFrame(detailed)
    detailed_df.to_csv(os.path.splitext(args.data)[0] + "_detailed_predictions.csv", index=False)

    # extract predicted events from gate stream
    gate_events = extract_predicted_events(times, gate_output)
    # parse GATE events from label file
    label_events = parse_labels(args.labels)

    print(f"Found {len(label_events)} LABEL events and {len(gate_events)} GATE events.")

    # match events with gate_delay tolerance
    TP, FP, FN, matched_preds = match_events(label_events, gate_events)

    # compute precision/recall/f1
    if TP + FP == 0:
        precision = 0.0
    else:
        precision = TP / (TP + FP)
    if TP + FN == 0:
        recall = 0.0
    else:
        recall = TP / (TP + FN)
    if precision + recall > 0:
        f1 = 2 * precision * recall / (precision + recall)
    else:
        f1 = 0.0

    print("\n=== Event-level evaluation ===")
    print(f"TP: {TP}, FP: {FP}, FN: {FN}")
    print(f"Precision: {precision:.4f}, Recall: {recall:.4f}, F1: {f1:.4f}")

    # Save event-level summary
    summary = {
        "TP": TP, "FP": FP, "FN": FN,
        "precision": precision, "recall": recall, "f1": f1,
        "n_label": len(label_events), "n_gate": len(gate_events)
    }
    pd.DataFrame([summary]).to_csv(os.path.splitext(args.data)[0] + "_event_metrics.csv", index=False)

    # Save lists of GATE, predicted, matched/unmatched events for inspection
    pd.DataFrame(label_events, columns=["label_start","label_end"]).to_csv(os.path.splitext(args.data)[0] + "_label_events.csv", index=False)
    pd.DataFrame(gate_events, columns=["gate_start","gate_end"]).to_csv(os.path.splitext(args.data)[0] + "_gate_events.csv", index=False)
    

    # Save FP and FN details (timestamps and indices)
    fp_rows = []
    fn_rows = []
    # False positives -> predicted events indices not matched
    for p_idx, (ps, pe) in enumerate(gate_events):
        if p_idx not in matched_preds:
            fp_rows.append({"gate_start": ps, "gate_end": pe})
    # False negatives -> GATE events not matched
    # build matched gate set: for simplicity compare by matching algorithm again (could track)
    matched_gate_idxs = []
    for g_idx, (gs, ge) in enumerate(label_events):
        window_start = gs - 1.0
        window_end = ge + 8.5
        matched = False
        for p_idx, (ps, pe) in enumerate(gate_events):
            if not (pe < window_start or ps > window_end):
                matched = True
                matched_gate_idxs.append(g_idx)
                break
        if not matched:
            fn_rows.append({"gate_start": gs, "gate_end": ge})

    pd.DataFrame(fp_rows).to_csv(os.path.splitext(args.data)[0] + "_event_false_positives.csv", index=False)
    pd.DataFrame(fn_rows).to_csv(os.path.splitext(args.data)[0] + "_event_false_negatives.csv", index=False)

    print("Saved event-level FP/FN CSVs and diagnostics.")

# -----------------------------
# CLI
# -----------------------------
if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Validate fall detection pipeline.")
    parser.add_argument("--data", required=True, help="evaluation_file.csv")
    parser.add_argument("--labels", required=True, help="label.label")
    parser.add_argument("--model", required=True, help="path to model DLL/SO")
    parser.add_argument("--movement", required=True, help="path to movement DLL/SO")
    parser.add_argument("--gate", required=True, help="path to gate DLL/SO")
    args = parser.parse_args()
    run_validation(args)
