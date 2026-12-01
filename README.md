# 🤖 6-Wheel Bluetooth Controlled Smart Rover

A six-wheel Arduino-based robotic rover designed for Bluetooth remote control and environmental sensing. The rover uses **six DC gear motors** arranged as three motors on each side, an Arduino Nano control system, a motor driver, and an HC-05 Bluetooth module.

A **Raspberry Pi runs a Flask-based smart sensor dashboard** that reads temperature, humidity, and soil moisture from the Arduino over USB serial, reads gas status from an MQ-2 sensor on GPIO, and displays an approximate IP-based device location.

![6-Wheel Smart Rover](Rover.jpeg)

## 🚀 Features

- 📱 Bluetooth control using a mobile RC controller app
- 🛞 Six-wheel drive: 3 left motors + 3 right motors
- ⬆️ Forward and backward movement
- ↩️ Left and right pivot turns
- 🛑 Stop control
- 🌡️ Temperature monitoring (DHT11/DHT22)
- 💧 Humidity monitoring
- 🪴 Soil-moisture monitoring (analog)
- 🔥 MQ-2 gas detection
- 🌍 IP-based approximate device location
- 🗺️ OpenStreetMap location display
- 🌐 Flask-based live web dashboard (updates every 2 s)

## 🧩 System Architecture

```text
                 Bluetooth RC Controller App
                           │
                           │ Bluetooth
                           ▼
                    HC-05 Bluetooth Module
                           │
                           ▼
                       Arduino Nano
                           │
                     Motor Driver
                    ┌──────┴──────┐
                    ▼              ▼
              Left Motors     Right Motors
               M1 M2 M3        M4 M5 M6


    DHT11/22 ─┐
    Soil A0  ─┼──► Arduino Nano ──USB Serial (JSON, 9600 baud)──► Raspberry Pi
              │                                                       │
         MQ-2 ─┴───────────────► Raspberry Pi GPIO17 ◄────────────────┤
                                                                      ▼
                                                              Flask Server
                                                                      │
                                                                      ▼
                                                              Web Dashboard
