import cv2
import numpy as np
import serial
import requests
import asyncio

# Set up the serial communication with ESP32
try:
    esp32 = serial.Serial('COM7', 115200, timeout=2)  # Replace 'COM6' with your ESP32 port
    print("Connected to ESP32!")
except serial.SerialException as e:
    print(f"Failed to connect to ESP32: {e}")
    exit()

# Define color ranges in HSV
colors = {
    "Red": [(0, 120, 70), (10, 255, 255)],  # Adjusted Red range (Lower Range)
    "Green": [(40, 50, 50), (80, 255, 255)]  # Adjusted Green range
}

# ThingSpeak channel details
WRITE_API_KEY = "AOZ6AA12L7UCERQR"  # Replace with your ThingSpeak Write API Key
URL = f'https://api.thingspeak.com/update?api_key={WRITE_API_KEY}'

# Start video capture
cap = cv2.VideoCapture(0, cv2.CAP_DSHOW)
cap.set(cv2.CAP_PROP_FRAME_WIDTH, 1024)
cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 768)

# Initialize counters
red_count = 0
green_count = 0
other_object_count = 0

# Servo return tracking
red_servo_reset = False
green_servo_reset = False

# Define preprocessing function
def preprocess_frame(frame):
    return cv2.cvtColor(cv2.GaussianBlur(frame, (5, 5), 0), cv2.COLOR_BGR2HSV)

# Define function to send data to ThingSpeak
def update_thingspeak(red, green, other):
    try:
        response = requests.get(f'{URL}&field1={red}&field2={green}&field3={other}')
        if response.status_code == 200:
            print(f"Data sent to ThingSpeak: Red={red}, Green={green}, Other={other}")
        else:
            print(f"Failed to send data to ThingSpeak. Status code: {response.status_code}")
    except requests.RequestException as e:
        print(f"Failed to update ThingSpeak: {e}")

# Asynchronous function to handle ultrasonic data
async def handle_ultrasonic_data():
    global other_object_count
    while True:
        try:
            if esp32.in_waiting > 0:  # Check if data is available
                response = esp32.readline().decode('utf-8', errors='replace').strip()
                print(f"Received from ESP32: {response}")  # Debug print to see the raw message

                if response.lower() == "object detected":  # Match the exact message
                    other_object_count += 1
                    print("Ultrasonic: Object Detected!")  # Confirm detection in the log
                    update_thingspeak(red_count, green_count, other_object_count)
        except Exception as e:
            print(f"Error reading data: {e}")
        await asyncio.sleep(0.5)  # Avoid tight loops


# Asynchronous function to handle color detection
async def handle_color_detection():
    global red_count, green_count, red_servo_reset, green_servo_reset

    red_cooldown_time = 0  # Cooldown timestamp for red detection
    green_cooldown_time = 0  # Cooldown timestamp for green detection
    cooldown_duration = 7000  # 7 seconds cooldown in milliseconds

    while True:
        current_time = cv2.getTickCount() / cv2.getTickFrequency() * 1000  # Get the current time in milliseconds
        ret, frame = cap.read()
        if not ret:
            print("Failed to capture video")
            break

        hsv_frame = preprocess_frame(frame)

        # Initialize detection flags
        red_detected = green_detected = False

        for color_name, bounds in colors.items():
            lower = np.array(bounds[0], dtype=np.uint8)
            upper = np.array(bounds[1], dtype=np.uint8)
            mask = cv2.inRange(hsv_frame, lower, upper)
            mask = cv2.morphologyEx(mask, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_RECT, (5, 5)))

            contours, _ = cv2.findContours(mask, cv2.RETR_TREE, cv2.CHAIN_APPROX_SIMPLE)
            for contour in contours:
                if cv2.contourArea(contour) > 1000:  # Skip small contours
                    x, y, w, h = cv2.boundingRect(contour)
                    color_code = (0, 0, 255) if color_name == "Red" else (0, 255, 0)
                    cv2.rectangle(frame, (x, y), (x + w, y + h), color_code, 2)
                    cv2.putText(frame, color_name, (x, y - 10), cv2.FONT_HERSHEY_SIMPLEX, 0.6, color_code, 2)

                    # Red detection logic with cooldown
                    if color_name == "Red" and current_time >= red_cooldown_time:
                        red_detected = True
                        esp32.write(b'R')  # Trigger servo for Red
                        red_servo_reset = False
                        red_cooldown_time = current_time + cooldown_duration  # Set cooldown
                        break  # Stop further processing if Red is detected

                    # Green detection logic with cooldown
                    if color_name == "Green" and current_time >= green_cooldown_time and not red_detected:
                        green_detected = True
                        esp32.write(b'G')  # Trigger servo for Green
                        green_servo_reset = False
                        green_cooldown_time = current_time + cooldown_duration  # Set cooldown
                        break  # Stop further processing if Green is detected

        # Check if servos have returned to original positions
        if not red_detected and not red_servo_reset:
            red_count += 1
            red_servo_reset = True
            update_thingspeak(red_count, green_count, other_object_count)

        if not green_detected and not green_servo_reset:
            green_count += 1
            green_servo_reset = True
            update_thingspeak(red_count, green_count, other_object_count)

        # Display the video feed
        cv2.imshow("Color Detection", frame)

        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

        await asyncio.sleep(0.01)



# Main function to run tasks
async def main():
    await asyncio.gather(handle_ultrasonic_data(), handle_color_detection())

# Run the main function
try:
    asyncio.run(main())
except KeyboardInterrupt:
    print("Exiting...")

# Cleanup
cap.release()
cv2.destroyAllWindows()
esp32.close()
