from flask import Flask, render_template, jsonify
from gpiozero import DigitalInputDevice
import serial
import json
import threading
import time
import requests

app = Flask(__name__)

# ====================================================
# MQ-2 GAS SENSOR
# Most MQ-2 modules pull DOUT LOW when gas is detected.
# If your module is active HIGH, change GAS_ACTIVE_LOW to False.
# ====================================================
GAS_ACTIVE_LOW = True

try:
    mq2 = DigitalInputDevice(17)
except Exception as e:
    print(f"[WARN] MQ-2 sensor not available: {e}")
    mq2 = None


# ====================================================
# ARDUINO SERIAL CONNECTION
# Read the port from the environment so it's easy to
# change without editing code (e.g. /dev/ttyUSB1, COM4).
# ====================================================
import os

SERIAL_PORT = os.environ.get("SERIAL_PORT", "/dev/ttyUSB0")
SERIAL_BAUD = int(os.environ.get("SERIAL_BAUD", "9600"))

try:
    arduino = serial.Serial(SERIAL_PORT, SERIAL_BAUD, timeout=1)
    print(f"[INFO] Connected to Arduino on {SERIAL_PORT}")
except serial.SerialException as e:
    arduino = None
    print(f"[WARN] Arduino not connected on {SERIAL_PORT}: {e}")


# ====================================================
# LATEST SENSOR DATA (shared with /data route)
# ====================================================
LATEST_DATA = {"temp": None, "hum": None, "soil": None}
LATEST_DATA_LOCK = threading.Lock()


def serial_reader():
    """
    Background thread that continuously reads JSON lines
    from the Arduino and stores the latest values.
    This avoids blocking the Flask request handler and
    means /data always returns the most recent reading.
    """
    global LATEST_DATA

    if arduino is None:
        return

    while True:
        try:
            line = arduino.readline().decode(errors="ignore").strip()
            if not line.startswith("{"):
                # Ignore boot banner and any non-JSON debug lines
                continue

            payload = json.loads(line)

            with LATEST_DATA_LOCK:
                LATEST_DATA = {
                    "temp": payload.get("temp"),
                    "hum": payload.get("hum"),
                    "soil": payload.get("soil"),
                }
        except json.JSONDecodeError:
            # Malformed line — skip it
            continue
        except Exception as e:
            print(f"[WARN] Serial read error: {e}")
            time.sleep(1)


if arduino is not None:
    threading.Thread(target=serial_reader, daemon=True).start()


# ====================================================
# IP-BASED LOCATION (cached)
# ====================================================
LOCATION_CACHE = None


def get_ip_location():
    global LOCATION_CACHE

    if LOCATION_CACHE is not None:
        return LOCATION_CACHE

    try:
        r = requests.get("http://ip-api.com/json/", timeout=5)
        data = r.json()

        lat = data.get("lat")
        lon = data.get("lon")

        # Guard: without coordinates the map iframe breaks
        if lat is None or lon is None:
            return None

        LOCATION_CACHE = {
            "ip": data.get("query"),
            "city": data.get("city"),
            "region": data.get("regionName"),
            "country": data.get("country"),
            "lat": lat,
            "lon": lon,
        }
        return LOCATION_CACHE
    except Exception as e:
        print(f"[WARN] IP location lookup failed: {e}")
        return None


# ====================================================
# ROUTES
# ====================================================
@app.route("/")
def index():
    return render_template("dashboard.html", location=get_ip_location())


@app.route("/data")
def data():
    with LATEST_DATA_LOCK:
        sensor = dict(LATEST_DATA)

    if mq2 is not None:
        raw = mq2.value  # 1 or 0
        gas_detected = (raw == 0) if GAS_ACTIVE_LOW else (raw == 1)
    else:
        gas_detected = None

    return jsonify({
        "temperature": sensor["temp"],
        "humidity": sensor["hum"],
        "soil": sensor["soil"],
        "gas": gas_detected,
    })


if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
