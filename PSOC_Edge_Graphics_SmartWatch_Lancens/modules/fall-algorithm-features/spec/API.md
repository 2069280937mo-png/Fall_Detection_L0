# Fall Detection Watch – Public API Reference (v1)

This document defines the **public C APIs** exposed by the fall detection system.
It is intended for **firmware engineers** integrating the fall detection modules
into the RTOS application.

This document complements:
- *Fall_Detection_Watch_System_Spec_v1.pdf* (system-level behavior)
- Source headers (`fall_pipeline.h`, `data_logger.h`, etc.)

---

## General Assumptions

- All APIs are written in **C**
- Target OS: **FreeRTOS**
- IMU sampling rate: **~50 Hz**
- Timestamps are **monotonic milliseconds**
- All APIs are **non-blocking**
- No dynamic memory allocation is used

Unless explicitly stated, APIs are expected to be called from the **Cortex-M55** core.

---

## Common Types

### IMU Sample

```c
typedef struct {
    int16_t ax;
    int16_t ay;
    int16_t az;
    uint32_t ts;   // timestamp in milliseconds (monotonic)
} imu_sample_t;
```

Raw IMU values are stored in sensor LSB units.
Conversion to physical units (g) is handled internally by the fall pipeline.

---

## fall_pipeline API

The fall pipeline is **safety-critical** and orchestrates fall detection,
stillness confirmation, and snapshot recording.

### Initialization

```c
void fall_pipeline_init(void);
```

**Description**
- Initializes internal state of model, movement, gate, and snapshot modules

**Call context**
- Called once at system boot
- M55 core
- Before any IMU samples are processed

---

### Main Processing Step

```c
fall_event_t fall_pipeline_step(const imu_sample_t *sample);
```

**Description**
- Processes one IMU sample
- Runs model inference, movement analysis, and gate logic
- Triggers snapshot capture on confirmed fall

**Call context**
- Called at **IMU rate (~50 Hz)**
- From IMU task or sensor dispatcher
- Must be non-blocking and deterministic

**Return value**
- `FALL_EVENT_NONE` – no fall confirmed
- `FALL_EVENT_DETECTED` – fall confirmed (edge-triggered)

---

### User Interaction

```c
void fall_pipeline_user_cancel(void);
void fall_pipeline_user_confirm(void);
```

**Description**
- Records user response to a fall event
- Does not affect snapshot capture or fall detection logic

**Call context**
- Called from UI / touch / button task
- May be called during or after snapshot recording

**Notes**
- Cancelled falls are still recorded and flagged as false positives

---

### Snapshot Record Access

```c
const void *fall_pipeline_get_record(void);
uint32_t fall_pipeline_get_record_size(void);
```

**Description**
- Provides access to the most recent completed fall snapshot

**Usage**
```c
const void *record = fall_pipeline_get_record();
if (record != NULL) {
    uint32_t size = fall_pipeline_get_record_size();
    // publish or store record
}
```

**Guarantees**
- Pointer is valid only after fall confirmation
- Record remains valid until next fall is detected

---

## data_logger API

The data logger provides **continuous, best-effort, downsampled motion logging**.
It is independent of fall detection correctness.

### Initialization

```c
void data_logger_init(void);
```

**Description**
- Initializes internal buffers and state
- Logging is enabled by default

**Call context**
- Called once at system boot
- M55 core

---

### Enable / Disable Logging

```c
void data_logger_enable(bool enable);
```

**Description**
- Enables or disables downsampled logging

**Usage**
- Can be used to reduce power consumption
- Can be disabled during charging, sleep, or debug

---

### Push IMU Sample

```c
void data_logger_push(const imu_sample_t *sample);
```

**Description**
- Pushes a raw IMU sample into the logger
- Internally downsamples to configured output rate (default: 5 Hz)

**Call context**
- Called at **IMU rate (~50 Hz)**
- Best-effort, non-blocking

---

### Buffer Access

```c
const imu_sample_t *data_logger_get_buffer(void);
uint32_t data_logger_get_count(void);
uint32_t data_logger_get_capacity(void);
```

**Description**
- Provides access to the internal ring buffer
- Buffer contains the most recent downsampled samples

**Notes**
- Data order is chronological within the buffer
- Oldest samples are overwritten when capacity is exceeded

---

### Clear Buffer

```c
void data_logger_clear(void);
```

**Description**
- Clears all stored downsampled samples
- Does not affect enable/disable state

---

## Threading & Safety Notes

- APIs are **not thread-safe** unless externally serialized
- Typical usage:
  - IMU task → `fall_pipeline_step()` and `data_logger_push()`
  - UI task → user interaction APIs
  - Comms task → snapshot / logger buffer access

If cross-core access (M33) is required, synchronization must be handled by firmware.

---

## Versioning

- API version: **v1**
- Breaking changes require a new major version
- Minor additions should be backward compatible

---

## End of Document
