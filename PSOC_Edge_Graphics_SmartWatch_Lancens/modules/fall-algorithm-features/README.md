# Fall Detection Watch – System Overview

This repository contains the **on-device fall detection system** designed for an RTOS-based smartwatch.

## Overview

The system provides:
- Real-time fall detection using IMU data and ML inference
- Stillness-based fall confirmation
- Pre- and post-fall IMU snapshot recording
- Continuous downsampled motion logging (5 Hz)
- Clean interfaces for UI interaction and MQTT upload

## Main Modules

- `fall_pipeline`
  - Orchestrates fall detection logic
  - Integrates model, movement, gate, and snapshot modules
  - Safety-critical

- `gate`
  - Confirms falls based on extended stillness after impact

- `snapshot`
  - Records 10 s pre-fall and 10 s post-fall IMU data
  - Stores user confirmation / cancellation flags

- `data_logger`
  - Continuously records downsampled IMU data at 5 Hz
  - Best-effort, non-critical logging

## Data Flow

IMU samples (50 Hz) are fanned out to:
- `fall_pipeline` for safety-critical detection
- `data_logger` for background logging

## IMU Configuration

The pipeline is calibrated for a **±4 g** full-scale range (`ACC_LSB_TO_G = 0.000122`).

### Axis Orientation

The sensor must be mounted so that the following hold when the device is stationary:

| Physical orientation | Expected model input |
|---|---|
| Hand held up (fingers pointing up) | Y = +1 g, X = 0, Z = 0 |
| Hand outstretched, palm facing front | X = −1 g, Y = 0, Z = 0 |
| Hand outstretched, palm facing up | Z = +1 g, X = 0, Y = 0 |

The pipeline remaps raw sensor axes internally to match the model's training orientation:
`model_X = s->ay`, `model_Y = s->ax`, `model_Z = −s->az`

If the physical mounting changes, update the three `datain[]` lines in `src/fall_pipeline.c`.

## RTOS Integration Requirements

Two firmware-side requirements must be met for correct operation:

1. **Optimization level** — `src/Model.c` and `src/Movement.c` must be compiled at `-O3` or `-Ofast`. These ImagiNet-generated files require the compiler to inline and simplify internal loops for numerical correctness. Lower optimization levels (`-O2`, `-Os`) will produce wrong model outputs.

2. **Thread synchronization** — The pipeline is not internally thread-safe. All calls that share pipeline state must be protected by a FreeRTOS mutex or critical section:
   - IMU task: `fall_pipeline_step()` and `data_logger_push()`
   - UI task: `fall_pipeline_user_cancel()` / `fall_pipeline_user_confirm()`
   - Comms task: `fall_pipeline_get_record()` / `data_logger_get_buffer()`

## Validation

The pipeline is validated against a labeled dataset of ~935 K samples (~5.2 hours, 177 labeled fall events) using `Test/run_pipeline.py`.

Latest results (event-level, tolerance: −1 s / +8.5 s):

| Metric | Value |
|---|---|
| Precision | 0.809 |
| Recall | 0.599 |
| F1 | 0.688 |

To re-run:
```sh
python Test/run_pipeline.py
```

The script compiles the pipeline as a shared library on first run. Detection thresholds are tunable in `include/Gate.h`.

## Power Considerations

- IMU + processing: ~350–450 µA average (excluding radio)
- MQTT / radio usage dominates power consumption and should be batched

## Documentation

- **spec/Fall_Detection_Watch_System_Spec_v1.pdf**  
  System-level architecture, timing, power, and responsibility boundaries.

- **spec/API.md**  
  Public C API reference for firmware integration, including function contracts,
  call frequency, and threading assumptions.

## Ownership

- Fall logic & data semantics: Algorithm / ML team
- MQTT transport & encoding: Firmware team
- Backend decoding: Shared

---
Version: v2
