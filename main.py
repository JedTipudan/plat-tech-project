import os
import cv2
import serial
import time
from datetime import datetime
import requests

# ---- CONFIG ----
SERIAL_PORT = 'COM3'
BAUDRATE = 9600
GOOGLE_SCRIPT_URL = "https://script.google.com/macros/s/AKfycbz_EDpX7yEw9gv_uXq5YzmgMuUEa2Q8MjiHSRQpAyCOMz9ywojdpbFGYoK5rEDM76cF/exec"
STUDENTS = {"C184B8A4":"Jed Tipudan","B2C3D4E5":"Maria Reyes"}

arduino = serial.Serial(SERIAL_PORT, BAUDRATE, timeout=1)
time.sleep(2)  # allow Arduino to reset

cam = cv2.VideoCapture(0)
face_cascade = cv2.CascadeClassifier(cv2.data.haarcascades+'haarcascade_frontalface_default.xml')

# Create faces folder if not exist
if not os.path.exists("faces"):
    os.makedirs("faces")

print("System ready... Tap RFID card.")

def send_result(success, name, uid):
    now = datetime.now()
    date_str = now.strftime("%Y-%m-%d")
    time_str = now.strftime("%H:%M:%S")
    
    # Send result to Arduino (LED + Blynk)
    msg = f"{'SUCCESS' if success else 'FAIL'}:{name}|{uid}|{date_str}|{time_str}\n"
    arduino.write(msg.encode())
    
    # Send to Google Sheet
    requests.post(GOOGLE_SCRIPT_URL, json={
        "id": uid,
        "name": name,
        "date": date_str,
        "time": time_str,
        "status": "Success" if success else "Failed"
    })
    
    print("Sent:", msg.strip())

try:
    while True:
        if arduino.in_waiting > 0:
            uid = arduino.readline().decode(errors='ignore').strip().upper()
            if uid:
                name = STUDENTS.get(uid, "Unknown")
                print(f"RFID detected: {uid} -> {name}")

                # 10-second delay for face positioning
                print("Please position your face...")
                start_wait = time.time()
                while time.time() - start_wait < 10:
                    ret, frame = cam.read()
                    if not ret: continue
                    cv2.imshow("Face Scanner", frame)
                    if cv2.waitKey(1) & 0xFF == ord('q'): raise KeyboardInterrupt()

                # Capture face
                ret, frame = cam.read()
                face_ok = False
                if ret:
                    gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
                    faces = face_cascade.detectMultiScale(gray, 1.3, 5)
                    if len(faces) > 0:
                        face_ok = True
                        for (x, y, w, h) in faces:
                            cv2.rectangle(frame, (x, y), (x+w, y+h), (0, 255, 0), 2)
                    # Save face in faces folder
                    filename = f"faces/{uid}_{datetime.now().strftime('%Y%m%d_%H%M%S')}.jpg"
                    cv2.imwrite(filename, frame)

                # Send result to Arduino + Google Sheet
                send_result(face_ok, name, uid)

        if cv2.waitKey(1) & 0xFF == ord('q'):
            break
        time.sleep(0.05)

except KeyboardInterrupt:
    print("Stopping...")

finally:
    cam.release()
    cv2.destroyAllWindows()
    arduino.close()
    print("Clean exit.")
