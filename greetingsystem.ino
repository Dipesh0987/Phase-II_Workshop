
#define TRIG_PIN 10
#define ECHO_PIN 9
#define PLAY_PIN 8

bool personDetected = false;

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(PLAY_PIN, OUTPUT);

  digitalWrite(PLAY_PIN, LOW);

  Serial.begin(9600);
  Serial.println("Ultrasonic Greeting System Started...");
}

void loop() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  int distance = duration * 0.0343 / 2;

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  if (distance > 0 && distance < 20) {

    if (personDetected == false) {

      Serial.println("PERSON_DETECTED");
      Serial.println("Playing Voice...");

      digitalWrite(PLAY_PIN, HIGH);
      delay(200);
      digitalWrite(PLAY_PIN, LOW);

      personDetected = true;
    }
  }

  if (distance >= 25 || distance == 0) {
    personDetected = false;
  }

  delay(100);
}
