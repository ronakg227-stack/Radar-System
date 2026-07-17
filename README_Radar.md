# 📡 Radar-Based Object Detection System

> **Real-time embedded object detection** using Arduino Uno and HC-SR04 ultrasonic sensor with a synchronized polling loop.

**Author:** Ronak Gupta | B.Tech ECE, Delhi Technological University  
**Hardware:** Arduino Uno · HC-SR04 Ultrasonic Sensor  
**Language:** Embedded C (Arduino)

---

## 📌 Project Overview

This project builds a real-time proximity detection system that continuously measures distance to nearby objects using ultrasonic sensing. A synchronized polling loop (non-blocking, millis()-based) minimizes latency while maintaining stable, low-overhead monitoring at 20 Hz. The system classifies objects into three proximity zones (NEAR / MID / FAR) and outputs structured data over Serial — enabling downstream integration with robotics, surveillance, or automation systems.

## 🔧 Hardware Requirements

| Component | Quantity | Notes |
|-----------|----------|-------|
| Arduino Uno | 1 | Any Uno-compatible board works |
| HC-SR04 Ultrasonic Sensor | 1 | Range: 2cm – 400cm |
| Jumper wires | 4 | Male-to-female |
| LED (optional) | 1 | Visual proximity indicator |
| 220Ω resistor (optional) | 1 | For LED current limiting |
| USB cable | 1 | For power + Serial Monitor |

## 🔌 Circuit Connections

```
HC-SR04    →    Arduino Uno
VCC        →    5V
GND        →    GND
TRIG       →    Pin 9
ECHO       →    Pin 10

LED(+)     →    Pin 13  (via 220Ω resistor)
LED(-)     →    GND
```

**Circuit Diagram:**

```
Arduino Uno
┌─────────────────────────┐
│          5V ────────────┼──── HC-SR04 VCC
│         GND ────────────┼──── HC-SR04 GND
│        Pin9 ────────────┼──── HC-SR04 TRIG
│       Pin10 ────────────┼──── HC-SR04 ECHO
│       Pin13 ────[220Ω]──┼──── LED(+) → LED(-) → GND
└─────────────────────────┘
```

## 📁 Files

```
radar-object-detection/
├── radar_object_detection.ino    ← Main Arduino sketch
└── README.md
```

## 🔍 How It Works

### 1. Ultrasonic Measurement
The HC-SR04 sensor works by:
1. Arduino sends a 10µs HIGH pulse on TRIG pin
2. Sensor emits 8 ultrasonic bursts at 40kHz
3. ECHO pin goes HIGH for the duration the sound takes to return
4. Distance = (echo_duration × speed_of_sound) / 2

```
Distance (cm) = (echo_duration_µs × 0.0343) / 2
```

### 2. Synchronized Polling Loop
Instead of using `delay()` which blocks all processing, the system uses `millis()`:
```cpp
if (currentTime - lastPollTime >= POLL_INTERVAL_MS) {
    lastPollTime = currentTime;
    float distance = measureDistance();
    // process result
}
```
This achieves **20 Hz refresh rate** (50ms interval) with zero blocking — other tasks (e.g., servo control, wireless TX) can run in between.

### 3. Detection Zones

| Zone | Distance | LED | Serial Status |
|------|----------|-----|---------------|
| **NEAR** (Alert) | < 20 cm | Fast blink | `ALERT!` |
| **MID** (Warning) | 20–50 cm | Steady ON | `WARNING` |
| **FAR** (Detected) | 50–100 cm | OFF | `FAR` |
| **NONE** | > 100 cm | OFF | `No object detected` |

### 4. Serial Output Format
```
Distance(cm) | Zone      | Status
-------------|-----------|------------------
23.4 cm      | MID       | Object approaching — warning
8.1 cm       | NEAR      | Object very close — ALERT!
---          | NONE      | No object detected
```

## 🚀 How to Run

1. **Download Arduino IDE** → [arduino.cc](https://www.arduino.cc/en/software)
2. **Wire the circuit** as shown above
3. **Open** `radar_object_detection.ino` in Arduino IDE
4. **Select board:** Tools → Board → Arduino Uno
5. **Select port:** Tools → Port → COMx (Windows) or /dev/ttyUSBx (Linux/Mac)
6. **Upload** (Ctrl+U)
7. **Open Serial Monitor** (Ctrl+Shift+M) → set baud rate to **9600**

## 📊 Validation

The system was tested across:
- **Distances:** 5 cm to 200 cm (hand, cardboard, wall)
- **Angles:** 0° to ~30° off-axis (sensor effective cone ≈ 15° each side)
- **Objects:** Flat wall, curved surface, small box

**Results:**
- Accuracy within ±2–3 cm at distances under 100 cm
- Stable readings with no false triggers at 50ms poll interval
- Consistent zone classification across repeated tests

## 🔗 Applications

- Obstacle detection for mobile robots
- Blind-spot warning in automation systems
- Contactless distance measurement
- Parking assist prototype
- Smart security proximity alerts

---
*Hardware project — no external dataset required. Fully self-contained embedded system.*
