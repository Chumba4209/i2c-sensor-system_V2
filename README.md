# Distributed I²C Sensor System

A distributed air quality monitoring system using I²C communication.

---

## System Architecture

```
Raspberry Pi 4B (I²C Master)
        │
        ├── I²C address 0x10 ──► ESP32-C3 Mini (Slave 1)
        │                              └── SGP30 (eCO₂) via SoftWire GPIO8/10
        │
        └── I²C address 0x11 ──► ESP32-C3 Mini (Slave 2)
                                       └── XENSIV PAS CO₂ via SoftWire GPIO8/10
```

Each slave uses the **same GPIO pins** (GPIO6=SDA, GPIO7=SCL) since they are
separate physical boards on their own I²C buses from the Pi's perspective.

---

## Hardware Wiring

### Pi → Slave 1 (SGP30)
| Raspberry Pi     | ESP32-C3 Mini |
|------------------|---------------|
| Pin 3 (SDA/GPIO2)| GPIO6 (SDA)   |
| Pin 5 (SCL/GPIO3)| GPIO7 (SCL)   |
| Pin 6 (GND)      | GND           |

### Slave 1 (ESP32-C3) → SGP30
| ESP32-C3 Mini | SGP30  |
|---------------|--------|
| GPIO8 (SDA)   | SDA    |
| GPIO10 (SCL)  | SCL    |
| 3V3           | VCC    |
| GND           | GND    |

### Pi → Slave 2 (PAS CO₂)
| Raspberry Pi     | ESP32-C3 Mini |
|------------------|---------------|
| Pin 3 (SDA/GPIO2)| GPIO6 (SDA)   |
| Pin 5 (SCL/GPIO3)| GPIO7 (SCL)   |
| Pin 6 (GND)      | GND           |

### Slave 2 (ESP32-C3) → PAS CO₂
| ESP32-C3 Mini | PAS CO₂ Board |
|---------------|---------------|
| GPIO8 (SDA)   | TX_SDA        |
| GPIO10 (SCL)  | SCL           |
| VBUS (5V)     | 5V            |
| 3V3           | 3.3V          |
| GND           | GND           |
| GND           | PSEL          |
| GND           | PWM_DIS       |

---

## Folder Structure

```
i2c-sensor-system/
│
├── firmware/
│   ├── slave1/               # SGP30 — I²C address 0x10
│   │   ├── platformio.ini
│   │   └── src/main.cpp
│   │
│   └── slave2/               # PAS CO₂ — I²C address 0x11
│       ├── platformio.ini
│       └── src/main.cpp
│
├── raspberry_pi/
│   ├── test_read.py                    # Verify Slave 1 (SGP30)
│   ├── test_read_slave2.py             # Verify Slave 2 (PAS CO₂)
│   ├── pipeline_thingspeak.py          # SGP30 → ThingSpeak
│   ├── pipeline_adafruit.py            # SGP30 → AdafruitIO
│   ├── pipeline_mongo.py               # SGP30 → MongoDB Atlas
│   ├── pipeline_pasco2_thingspeak.py   # PAS CO₂ → ThingSpeak
│   ├── pipeline_pasco2_adafruit.py     # PAS CO₂ → AdafruitIO
│   └── pipeline_pasco2_mongo.py        # PAS CO₂ → MongoDB Atlas
│
├── dashboard/
│   └── index.html            # Live Chart.js dashboard (reads from ThingSpeak)
│
├── .gitignore
└── README.md
```

---

## Raspberry Pi Setup

```bash
# 1. Enable I²C
sudo raspi-config   # Interface Options → I2C → Yes

# 2. Install dependencies
sudo apt install -y i2c-tools python3-pip python3-smbus
pip3 install smbus2 requests pymongo --break-system-packages

# 3. Verify bus (both slaves should appear after flashing)
sudo i2cdetect -y 1
# Expected: 0x10 and 0x11 both visible
```

---

## Running the Pipelines

Each pipeline runs independently. Open separate SSH sessions for each:

```bash
# Slave 1 — SGP30 pipelines
python3 ~/pipeline_thingspeak.py
python3 ~/pipeline_adafruit.py
python3 ~/pipeline_mongo.py

# Slave 2 — PAS CO₂ pipelines
python3 ~/pipeline_pasco2_thingspeak.py
python3 ~/pipeline_pasco2_adafruit.py
python3 ~/pipeline_pasco2_mongo.py
```

---

## Cloud Platform Config

| Platform     | Slave 1 (SGP30)            | Slave 2 (PAS CO₂)              |
|--------------|----------------------------|---------------------------------|
| ThingSpeak   | Channel 3309549, field1    | Separate channel, field1        |
| AdafruitIO   | Feed: ec02-level           | Feed: pasco2-level (create it)  |
| MongoDB Atlas| DB: CO2_Meter, col: sgp30  | DB: CO2_Meter, col: pasco2      |

---

## Key Technical Notes

- **Arduino Wire slave mode** is unstable on ESP32-C3 — ESP-IDF `driver/i2c.h` used instead
- **ESP32-C3 has one hardware I²C peripheral** — SoftWire used for sensor side (GPIO8/10)
- **Common GND wire** between Pi and each ESP32-C3 is mandatory
- **PAS CO₂ updates every ~10 seconds** in continuous mode (vs 1s for SGP30)
- **SGP30 outputs 400 ppm** for first 15–30 mins during calibration — this is normal

---

*by Cynthia Kipruto 
