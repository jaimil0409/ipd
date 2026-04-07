# Edge-AI Liquid Anomaly Detection (Simulation Mode)

An ultra-lightweight, $O(1)$ memory machine learning pipeline designed to detect time-series anomalies (leakage) in liquid containers. This repository contains the **Simulation Mode** version of the code, allowing developers to test the mathematical pipeline on an ESP32 without requiring physical sensors.

## 📝 Project Overview
Traditional machine learning models for Change Point Detection (like Isolation Forests) require heavy $O(N)$ space complexity, making them unsuitable for constrained edge devices. 

This project implements a ground-up mathematical pipeline utilizing Digital Signal Processing (DSP) and Online Statistical Learning. It runs in strict $O(1)$ constant time and space, allowing an ESP32 to self-calibrate to a container's natural micro-fluctuations and detect leaks with high accuracy, completely independent of cloud computing.

## 🧠 The Mathematical Pipeline
The system processes data in a 4-stage pipeline designed for a single-precision Floating-Point Unit (FPU):

1. **Slew Rate Limiter (Outlier Rejection):** Instantly discards hardware glitches and "ghost" echoes from the ultrasonic sensor by checking physical limit boundaries before processing.
2. **EMA Smoothing:** Applies an Exponential Moving Average (Low-Pass Filter) to smooth natural surface micro-ripples in the liquid.
3. **Circular Queue Array:** The data is stored in a modulo-indexed ring buffer to calculate the discrete finite difference (rate of change) over a 50-second moving window using just 200 bytes of RAM.
4. **Welford's Online Algorithm (ML Baseline):** During the boot phase, the system incrementally calculates the running mean and variance of the liquid's rate of change. It establishes a $3\sigma$ (3 standard deviations) statistical threshold to dynamically flag anomalous drops in volume.

## 🚀 Running the Simulation
This specific script requires **no external hardware** other than an ESP32. It programmatically generates realistic sensor noise and injects two distinct anomaly events to prove the robustness of the ML pipeline.

### Steps to Run:
1. Flash the `.ino` or `.cpp` file to your ESP32.
2. Open the Serial Monitor (Baud Rate: `115200`).
3. Observe the pipeline in action.

### The Simulation Timeline:
* **T=0s to T=60s (Calibration Phase):** The ESP32 reads simulated noisy data, calculates the variance, and locks in a machine-learned trigger threshold.
* **T=65s (The Hardware Glitch):** The code injects a massive 5000-microsecond spike (simulating a cheap sensor misfiring). 
  * *Result:* The Slew Rate Limiter intercepts the bad data and prints `GHOST READING BLOCKED`, protecting the ML baseline.
* **T=70s (The Leak Event):** The code simulates a steady, continuous drop in the water level.
  * *Result:* The calculated rate of change breaks the $3\sigma$ threshold, triggering the `STATISTICAL LEAKAGE TRIGGERED` alarm.

## 📊 Performance Footprint
* **Time Complexity:** $O(1)$ per inference cycle.
* **Space Complexity:** $O(1)$ static allocation.
* **SRAM Usage:** ~233 bytes (Consumes < 0.05% of ESP32 capacity, leaving the processor entirely free for Wi-Fi/Bluetooth/MQTT stacks).

## 🔭 Future Scope: Non-Stationary Environments
Currently, this model assumes a stationary environment after the initial boot calibration. For V2 commercial deployment in highly dynamic environments (e.g., monitoring fuel tanks in trucks across drastically changing climates), the static Welford's Algorithm can be upgraded to the **Inverse Welford's Algorithm** (similar to the RAID framework). This allows the edge device to incrementally "forget" aging data and slide its baseline to adapt to long-term sensor degradation and concept drift.
