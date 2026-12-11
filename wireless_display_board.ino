
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Initialize LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

void setup() {

  // Start Serial Monitor
  Serial.begin(9600);

  // Initialize LCD
  lcd.init();
  lcd.backlight();

  // Welcome message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Hi Welcome!");

  lcd.setCursor(0, 1);
  lcd.print("Serial Ready");

  Serial.println("========================");
  Serial.println("Arduino LCD Display");
  Serial.println("========================");
  Serial.println("Type your message below.");
  Serial.println("Press Enter to display it.");
}

void loop() {

  // Check whether data is available
  if (Serial.available() > 0) {

    // Read message until Enter
    String message = Serial.readStringUntil('\n');

    message.trim();

    if (message.length() > 0) {

      // Display received message in Serial Monitor
      Serial.print("Message received: ");
      Serial.println(message);

      // Display message on LCD
      lcd.clear();

      lcd.setCursor(0, 0);
      lcd.print(message.substring(0, 16));

      Serial.println("Message displayed on LCD!");
    }
  }
}
