#include <SoftwareSerial.h>

SoftwareSerial bluetooth(2, 3);

#define LED_PIN 13

void setup() {
  Serial.begin(9600);
  bluetooth.begin(9600);

  pinMode(LED_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
}

void loop() {

  if (bluetooth.available()) {

    char command = bluetooth.read();

    if (command == '1') {
      digitalWrite(LED_PIN, HIGH);
      Serial.println("LED ON");
    }

    else if (command == '0') {
      digitalWrite(LED_PIN, LOW);
      Serial.println("LED OFF");
    }
  }
}