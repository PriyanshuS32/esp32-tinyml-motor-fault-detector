# Edge AI Motor & Wheel Fault Detector on ESP32 (Zero-Budget TinyML)

Real-time embedded anomaly and mechanical fault detection for dual DC motors using an **ESP32**, **INA219** current/voltage sensor, **TB6612FNG** motor driver, and a quantized (`int8`) **Edge Impulse** neural network—built using existing bench hardware at ₹0 additional cost.

## Overview

Mechanical resistance, wheel drag, or partial stalling alters the current draw and bus voltage dynamics of small DC drivetrains. This project captures 100 Hz current (`mA`) and bus voltage (`V`) time-series signals from a dual-motor chassis, extracts spectral features in a 750 ms sliding window, and runs on-device `int8` inference directly on an ESP32.

## Hardware Setup

| Component | Role | Pins / Notes |
| :--- | :--- | :--- |
| **ESP32 DevKit** | Microcontroller & on-device inference | I2C (`SDA: 21`, `SCL: 22`), LEDC PWM (`20 kHz`, 8-bit) |
| **TB6612FNG** | Dual H-bridge motor driver | `PWMA: 32, AIN1: 25, AIN2: 33` / `PWMB: 14, BIN1: 27, BIN2: 26` |
| **INA219** | High-side DC current & bus voltage sensor | 100 Hz sampling over I2C |
| **Dual DC Motors** | Drivetrain load under test | Lifted bench test at PWM duty `100 / 255` |
| **AA Battery Pack** | Motor power rail | Nominal ~6.1 V |
| **22 µF Capacitor** | Power-rail decoupling | Placed across sensor supply rail to suppress switching ripple |

## Engineering Challenges & Hardware Fixes

Building reliable TinyML on low-cost motor hardware required solving several real-world signal integrity and power issues before training:

1. **Supply Sag & Audible PWM Noise:** Lowered motor PWM duty cycle to `100` and raised the ESP32 `ledc` PWM frequency to `20,000 Hz` to eliminate audible coil whine and reduce brownouts on AA cells.
2. **I2C / INA219 Outlier Spikes:** Filtered transient sensor glitches (`current > 1000 mA`, `voltage <= 0.1 V`, or `voltage > 7.5 V`) in firmware using last-known-good sample holding so I2C noise would not masquerade as mechanical faults.
3. **Power-Rail Stabilization:** Added a `22 µF` decoupling capacitor across the sensor rail, stabilizing bus voltage (`4.84–6.10 V`) and producing repeatable current waveforms (~`260–320 mA` steady running, ~`500 mA` startup transients, `0 mA` during programmed stops).
4. **Balanced Dataset Curation:** Maintained a strict 1:1 class balance (`3 normal` vs. `3 fault` runs) across repeatable forward, reverse, and differential-turn drive cycles, simulating faults via controlled 1–2 second wheel resistance/drag intervals.

## Edge Impulse Pipeline & Model Performance

* **Input Axes:** `current_mA`, `voltage_V` at `100 Hz`
* **Windowing:** `750 ms` window size (`75` samples × `2` axes = `150` inputs per frame)
* **DSP Block:** Spectral Analysis (`26` extracted features)
* **Classifier:** Neural Network (`26 -> 20 -> 10 -> 2`), quantized to **`int8`**

### Validation Metrics (`Quantized int8`)

| Metric | Score |
| :--- | :--- |
| **Overall Validation Accuracy** | **83.3%** |
| **Validation Loss** | **0.53** |
| **FAULT Recall / F1-Score** | **100.0% / 0.86** |
| **NORMAL Recall / F1-Score** | **66.7% / 0.80** |

*Note on Operating Trade-off:* The model prioritizes high fault sensitivity (`100%` validation recall on `FAULT`) while using a 3-window majority vote in firmware to smooth brief single-window spikes during free-spinning operation.

## Live ESP32 Inference Output

Sample `115200` baud Serial Monitor log running `run_classifier()` on the ESP32 during free-spinning operation:

```text
NORMAL: 0.88 | FAULT: 0.12 -> NORMAL
NORMAL: 0.84 | FAULT: 0.16 -> NORMAL
NORMAL: 0.91 | FAULT: 0.09 -> NORMAL
NORMAL: 0.79 | FAULT: 0.21 -> NORMAL
NORMAL: 0.86 | FAULT: 0.14 -> NORMAL
NORMAL: 0.92 | FAULT: 0.08 -> NORMAL
NORMAL: 0.81 | FAULT: 0.19 -> NORMAL
NORMAL: 0.89 | FAULT: 0.11 -> NORMAL
NORMAL: 0.85 | FAULT: 0.15 -> NORMAL
NORMAL: 0.90 | FAULT: 0.10 -> NORMAL
