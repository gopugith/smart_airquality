import cv2
import numpy as np
import requests
import threading
import time

# ==============================
# CONFIG
# ==============================
CAMERA_URL = "http://192.168.4.1/stream"   # Snapshot image URL
AIR_URL = "http://192.168.4.1/air"
LED_URL = "http://192.168.4.1/led"

LED_KEYS = {
    '1': 'green',
    '2': 'red',
    '3': 'yellow'
}

air_status = "N/A"

# Reusable session for faster HTTP
session = requests.Session()

# ==============================
# AIR QUALITY THREAD
# ==============================
def read_air_quality():
    global air_status
    while True:
        try:
            r = session.get(AIR_URL, timeout=1)
            if r.status_code == 200:
                val = r.text.strip()
                if val == "0":
                    air_status = "AIR ALERT"
                elif val == "1":
                    air_status = "NORMAL"
                else:
                    air_status = "UNKNOWN"
            else:
                air_status = "Error"
        except:
            air_status = "Offline"
        time.sleep(1)

threading.Thread(target=read_air_quality, daemon=True).start()

# ==============================
# LED CONTROL FUNCTION
# ==============================
def control_led(led_name, state):
    try:
        session.get(f"{LED_URL}?led={led_name}&state={state}", timeout=1)
        print(f"{led_name} LED → {state}")
    except:
        print("LED command failed")

# ==============================
# MAIN CAMERA LOOP
# ==============================
print("Running... Press keys 1,2,3 for LEDs, 0 for OFF, Q to quit")

while True:
    try:
        # ---- Fetch image frame ----
        r = session.get(CAMERA_URL, timeout=2)
        img = np.frombuffer(r.content, dtype=np.uint8)
        frame = cv2.imdecode(img, cv2.IMREAD_COLOR)

        if frame is None:
            print("Decode error")
            continue

        # ---- AIR TEXT OVERLAY ----
        text_color = (0, 0, 255) if air_status == "AIR ALERT" else (0, 255, 0)

        cv2.putText(frame, f"AIR: {air_status}", (10, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 1, text_color, 2)

        # ---- Show Window ----
        cv2.imshow("ESP32-CAM Stream", frame)

        # ---- KEY CONTROL ----
        key = cv2.waitKey(1)
        if key != -1:  # A key is pressed
            key_char = chr(key & 0xFF)

            if key_char == 'q':
                break

            elif key_char in LED_KEYS:
                control_led(LED_KEYS[key_char], "on")

            elif key_char == '0':
                for led in LED_KEYS.values():
                    control_led(led, "off")

    except Exception as e:
        print("Error:", e)

cv2.destroyAllWindows()




# import cv2
# import numpy as np
# import requests
# import threading
# import time

# # =============================
# # Configuration
# # =============================
# CAMERA_URL = "http://192.168.4.1/stream"  # ESP32-CAM snapshot URL
# AIR_URL = "http://192.168.4.1/air"        # Air quality reading
# LED_URL = "http://192.168.4.1/led"       # LED control endpoint

# # Mapping keys to LED names
# LED_KEYS = {
#     '1': 'green',
#     '2': 'red',
#     '3': 'yellow'
# }

# # Air quality variable
# air_quality = "N/A"

# # =============================
# # Function to read air quality periodically
# # =============================
# def read_air_quality():
#     global air_quality
#     while True:
#         try:
#             r = requests.get(AIR_URL, timeout=1)
#             if r.status_code == 200:
#                 air_quality = r.text
#             else:
#                 air_quality = "Error"
#         except:
#             air_quality = "Offline"
#         time.sleep(1)  # Read every 1 second

# # Start air quality thread
# threading.Thread(target=read_air_quality, daemon=True).start()

# # =============================
# # Function to control LED
# # =============================
# def control_led(led_name, state):
#     try:
#         requests.get(f"{LED_URL}?led={led_name}&state={state}", timeout=1)
#         print(f"{led_name} LED set to {state}")
#     except:
#         print("Failed to send LED command")

# # =============================
# # Main camera loop
# # =============================
# print("Camera stream opened. Press 'q' to quit.")
# while True:
#     try:
#         # Fetch single frame
#         r = requests.get(CAMERA_URL, stream=True, timeout=2)
#         if r.status_code != 200:
#             print("Failed to get frame")
#             continue

#         img_arr = np.frombuffer(r.content, dtype=np.uint8)
#         frame = cv2.imdecode(img_arr, cv2.IMREAD_COLOR)
#         if frame is None:
#             print("Failed to decode frame")
#             continue

#         # Overlay air quality
#         cv2.putText(frame, f"AIR: {air_quality}", (10, 30),
#                     cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 0, 255), 2)

#         # Show frame
#         cv2.imshow("ESP32-CAM Stream", frame)

#         # Key press handling
#         key = cv2.waitKey(1) & 0xFF
#         if key == ord('q'):
#             break
#         elif chr(key) in LED_KEYS:
#             control_led(LED_KEYS[chr(key)], "on")
#         elif chr(key) == '0':
#             # Turn all LEDs off
#             for led in LED_KEYS.values():
#                 control_led(led, "off")

#     except KeyboardInterrupt:
#         break
#     except Exception as e:
#         print("Error:", e)

# cv2.destroyAllWindows()
