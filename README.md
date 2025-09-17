#  Conveyor Belt Color Sorting System
An image processing-based conveyor belt system using ESP32 for real-time color sorting. Combines low-cost materials, 3D-printed parts, and IoT integration for monitoring and control. Designed as a scalable, educational, and prototype for automation research and learning


An **IoT-enabled conveyor belt prototype** that uses **ESP32 microcontroller**, **ultrasonic sensing**, **servo actuators**, and **computer vision (OpenCV)** to automatically detect and sort objects by color. The system integrates with **ThingSpeak** for real-time data logging and monitoring.

---

##  Project Overview
This project demonstrates a **low-cost, scalable automation system** designed for educational and small-scale industrial applications. It combines:

- **ESP32 firmware** for motor control, ultrasonic sensing, LED feedback, and servo actuation.
- **Python image processing** with OpenCV to detect object colors (Red/Green).
- **Serial communication** between Python and ESP32 for real-time actuation.
- **ThingSpeak IoT integration** for cloud-based monitoring of sorted object counts.

---

## 🛠️ Features
- 🎥 **Computer Vision**: Detects red and green objects using HSV color filtering.
- ⚙️ **Servo Sorting**: Directs objects into bins based on detected color.
- 📡 **Ultrasonic Sensor**: Detects object presence on the conveyor.
- 💡 **LED Ring**: Provides visual feedback during operation.
- 🔌 **Relay Control**: Manages the conveyor belt motor via rocker switch.
- ☁️ **IoT Logging**: Sends object counts (Red, Green, Other) to ThingSpeak.

---

## ⚡ Hardware Requirements
- ESP32 Dev Board
- Ultrasonic Sensor (HC-SR04 or equivalent)
- WS2812B LED Ring (8 LEDs)
- 2x Servo Motors (SG90 or similar)
- Relay Module + DC Motor (for conveyor belt)
- Rocker Switch
- USB Camera (for OpenCV)
- 3D-printed or fabricated conveyor belt structure

---

## 💻 Software Requirements
- Arduino IDE with:
  - `ESP32Servo.h`
  - `Adafruit_NeoPixel.h`
- Python 3.x with:
  - `opencv-python`
  - `numpy`
  - `pyserial`
  - `requests`
  - `asyncio`

---

## 🔧 Setup & Usage
1. **Upload ESP32 Code**  
   - Open `esp32_firmware/conveyor_sorting.ino` in Arduino IDE.  
   - Select ESP32 board and correct COM port.  
   - Upload the sketch.

2. **Run Python Script**  
   - Connect USB camera.  
   - Update `COM_PORT` in `color_sorting.py` to match your ESP32.  
   - Replace `WRITE_API_KEY` with your ThingSpeak key.  
   - Run:
     ```bash
     python color_sorting.py
     ```

3. **Operation**  
   - Place objects on the conveyor.  
   - Camera detects color → Python sends command → ESP32 actuates servo.  
   - Counts are logged to ThingSpeak.

---

## 📊 ThingSpeak Integration
- Field1 → Red object count  
- Field2 → Green object count  
- Field3 → Other object count  

You can visualize real-time graphs on your ThingSpeak channel.
