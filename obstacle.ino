#include <Servo.h>  // Servo motor library

// Pin numbers
const byte TRIG_PIN = 2;        // Ultrasonic trigger
const byte ECHO_PIN = 3;        // Ultrasonic echo
const byte LEFT_IN1 = 4;        // Left motor pin
const byte LEFT_IN2 = 5;        // Left motor pin
const byte RIGHT_IN1 = 6;       // Right motor pin
const byte RIGHT_IN2 = 7;       // Right motor pin
const byte SERVO_PIN = 9;       // Servo motor pin

Servo scanner;  // Create servo object


// Measure distance from obstacle
long distanceCm() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  // Send sound pulse
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Get echo time
  long duration = pulseIn(ECHO_PIN, HIGH, 25000);

  // No object detected
  if (duration == 0) return 400;

  // Convert time to distance
  return duration / 58;
}


// Stop both motors
void stopCar() {
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, LOW);
}

// Move the car forward
void forwardCar() {
  digitalWrite(LEFT_IN1, HIGH);
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN1, HIGH);
  digitalWrite(RIGHT_IN2, LOW);
}

// Move the car backward
void reverseCar() {
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, HIGH);
  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, HIGH);
}


// Turn the car left
void turnLeft() {
  digitalWrite(LEFT_IN1, LOW);
  digitalWrite(LEFT_IN2, HIGH);
  digitalWrite(RIGHT_IN1, HIGH);
  digitalWrite(RIGHT_IN2, LOW);
}

// Turn the car right
void turnRight() {
  digitalWrite(LEFT_IN1, HIGH);
  digitalWrite(LEFT_IN2, LOW);
  digitalWrite(RIGHT_IN1, LOW);
  digitalWrite(RIGHT_IN2, HIGH);
}

// Check distance at a given angle
long lookAt(byte angle) {
  scanner.write(angle);  // Move servo
  delay(350);            // Wait for sensor
  return distanceCm();   // Get distance
}


// Runs once when the car starts
void setup() {
  // Set sensor pins
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  // Set motor pins
  pinMode(LEFT_IN1, OUTPUT);
  pinMode(LEFT_IN2, OUTPUT);
  pinMode(RIGHT_IN1, OUTPUT);
  pinMode(RIGHT_IN2, OUTPUT);
  // Start servo
  scanner.attach(SERVO_PIN);
  scanner.write(90);
  // Make sure car is stopped
  stopCar();
  delay(500);
}

// Runs repeatedly
void loop() {
  // Look straight
  scanner.write(90);
  // Check front distance
  long front = distanceCm();

  // If path is clear, move forward
  if (front > 25) {
    forwardCar();
    delay(50);
    return;
  }

  // Obstacle is too close
  stopCar();
  delay(150);
  // Move back a little
  reverseCar();
  delay(250);
  stopCar();
  // Check left and right
  long left = lookAt(150);
  long right = lookAt(30);
  // Look straight again
  scanner.write(90);

  
  // If left side is clearer, turn left
  if (left > right && left > 20) {
    turnLeft();
  // Otherwise, turn right
  } else if (right > 20) {
    turnRight();
  // If both sides are blocked, move back
  } else {
    reverseCar();
  }
  // Give time to turn
  delay(450);
  // Stop after turning
  stopCar();
}