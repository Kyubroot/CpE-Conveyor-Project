#include <ESP32Servo.h>
#include <Adafruit_NeoPixel.h>

// Define pins for ultrasonic sensor
#define TRIG_PIN 17  // Trig pin of the ultrasonic sensor
#define ECHO_PIN 5   // Echo pin of the ultrasonic sensor
#define DISTANCE_THRESHOLD 13  // Distance threshold in cm

// Define LED ring
#define LED_PIN 4  // Pin for WS2812B data pin
#define NUM_LEDS 8  // Number of LEDs in the WS2812B ring
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Servo control pins
Servo myServoRed;              // Servo for red detection
Servo myServoGreen;            // Servo for green detection
int servoPinRed = 13;          // Pin for red detection servo
int servoPinGreen = 27;        // Pin for green detection servo
const int switchPin = 2;       // Pin for the rocker switch
const int relayPin = 14;       // Pin for the relay controlling the DC motor

// Servo angles and timeout
unsigned long lastCommandTimeRed = 0;    // Last time a command was received for red
unsigned long lastCommandTimeGreen = 0;  // Last time a command was received for green
const unsigned long timeout = 1000;      // 1-second timeout

int currentRedAngle = 90;    // Current angle of the red servo
int targetRedAngle = 90;     // Target angle for the red servo
int currentGreenAngle = 0;   // Current angle of the green servo
int targetGreenAngle = 0;    // Target angle for the green servo

// Ultrasonic detection flag
bool objectDetected = false; // Flag to track if an object was detected

// Relay state tracking
bool previousSwitchState = HIGH; // Track the previous state of the switch (initially HIGH)

void setup() {
  // Initialize Serial Monitor
  Serial.begin(9600);
  Serial.println("Setup Initialized!");

  // Set up ultrasonic sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize LEDs
  strip.begin();
  strip.show();
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, strip.Color(205, 157, 115));  // Warm white RGB values
  }
  strip.show();

  // Initialize servos
  myServoRed.attach(servoPinRed);
  myServoGreen.attach(servoPinGreen);
  myServoRed.write(currentRedAngle);       // Start red servo at 90 degrees
  myServoGreen.write(currentGreenAngle);   // Start green servo at 0 degrees

  // Configure pins
  pinMode(switchPin, INPUT_PULLUP); // Configure switch pin as input with internal pull-up resistor
  pinMode(relayPin, OUTPUT);        // Configure relay pin as output

  // Ensure the relay is OFF initially
  digitalWrite(relayPin, LOW);
}

void smoothMoveToTarget(Servo& servo, int& currentAngle, int targetAngle) {
  if (currentAngle != targetAngle) {
    int step = (currentAngle < targetAngle) ? 1 : -1; // Determine the direction of movement
    currentAngle += step;                              // Increment or decrement the angle
    servo.write(currentAngle);                         // Move the servo to the new angle
    delay(200);                                         // Small delay for smooth rotation
  }
}

void handleUltrasonicDetection() {
  long duration;
  int distance;

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  duration = pulseIn(ECHO_PIN, HIGH);
  distance = duration * 0.034 / 2;

  if (distance > 0 && distance <= DISTANCE_THRESHOLD) {
    if (!objectDetected) {
      Serial.println("Object Detected\n");
      objectDetected = true;
      delay(7000);
    }
  } else {
    objectDetected = false;
  }
}

void handleColorCommands() {
  static unsigned long redCommandStartTime = 0;
  static unsigned long greenCommandStartTime = 0;
  static bool redActive = false;
  static bool greenActive = false;

  // Check for new commands
  if (Serial.available() > 0) {
    char command = Serial.read();

    // Handle the Red command
    if (command == 'R' && !redActive) {
      targetRedAngle = 20;                    // Move to the specific degree for red
      myServoRed.write(targetRedAngle);
      currentRedAngle = targetRedAngle;
      redCommandStartTime = millis();         // Record the time when the command is issued
      redActive = true;                       // Mark the red servo as active
    }
    // Handle the Green command
    else if (command == 'G' && !greenActive) {
      targetGreenAngle = 70;                  // Move to the specific degree for green
      myServoGreen.write(targetGreenAngle);
      currentGreenAngle = targetGreenAngle;
      greenCommandStartTime = millis();       // Record the time when the command is issued
      greenActive = true;                     // Mark the green servo as active
    }
  }

  // Handle returning Red servo after 2 seconds
  if (redActive && millis() - redCommandStartTime >= 10000) {
    targetRedAngle = 90;                      // Return to the default position
    myServoRed.write(targetRedAngle);
    currentRedAngle = targetRedAngle;
    redActive = false;                        // Reset the red active flag
  }

  // Handle returning Green servo after 2 seconds
  if (greenActive && millis() - greenCommandStartTime >= 10000) {
    targetGreenAngle = 0;                     // Return to the default position
    myServoGreen.write(targetGreenAngle);
    currentGreenAngle = targetGreenAngle;
    greenActive = false;                      // Reset the green active flag
  }
}

void handleSwitchState() {
  int switchState = digitalRead(switchPin);

  if (switchState == LOW && previousSwitchState == HIGH) {  // Switch turned ON
    digitalWrite(relayPin, HIGH); // Turn the relay ON
    Serial.println("Switch ON: Relay ON");
  } else if (switchState == HIGH && previousSwitchState == LOW) {  // Switch turned OFF
    digitalWrite(relayPin, LOW); // Turn the relay OFF
    Serial.println("Switch OFF: Relay OFF");
  }

  // Update the previous state
  previousSwitchState = switchState;
}

void loop() {
  handleUltrasonicDetection();
  handleColorCommands();
  handleSwitchState();

  if (millis() - lastCommandTimeRed > timeout) {
    targetRedAngle = 90;
    smoothMoveToTarget(myServoRed, currentRedAngle, targetRedAngle);
  }

  if (millis() - lastCommandTimeGreen > timeout) {
    targetGreenAngle = 0;
    smoothMoveToTarget(myServoGreen, currentGreenAngle, targetGreenAngle);
  }
}
