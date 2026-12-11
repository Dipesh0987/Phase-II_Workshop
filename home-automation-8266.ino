
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Servo.h>

// WiFi details
const char* ssid = "SmartHome-ESP8266";
const char* password = "12345678";

// Pin connections
#define LED_PIN D1
#define RELAY_PIN D2
#define SERVO_PIN D5

// Relay logic
// Many relay modules are active LOW.
// Change these if your module is active HIGH.
#define RELAY_ON LOW
#define RELAY_OFF HIGH

// Web server
ESP8266WebServer server(80);

// Servo
Servo myServo;

// States
bool ledState = false;
bool fanState = false;
int servoAngle = 0;

// Web interface
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Smart Home Automation</title>

<style>
* { box-sizing: border-box; }

body {
  margin: 0;
  font-family: Arial;
  background: #101827;
  color: white;
  text-align: center;
}

header {
  background: #1e293b;
  padding: 25px;
}

h1 { color: #38bdf8; }

.container {
  max-width: 650px;
  margin: 20px auto;
  padding: 12px;
}

.card {
  background: #1e293b;
  padding: 25px;
  margin: 18px 0;
  border-radius: 15px;
}

.icon { font-size: 45px; }

.status { color: #94a3b8; }

button {
  padding: 13px 25px;
  margin: 8px;
  border: none;
  border-radius: 8px;
  color: white;
  font-weight: bold;
  cursor: pointer;
}

.on { background: #16a34a; }
.off { background: #dc2626; }

input[type=range] {
  width: 85%;
  accent-color: #38bdf8;
}

.angle {
  font-size: 28px;
  color: #38bdf8;
}
</style>
</head>

<body>

<header>
<h1>🏠 Smart Home</h1>
<p>Home Automation Control Panel</p>
</header>

<div class="container">

<div class="card">
<div class="icon">💡</div>
<h2>LED Light</h2>
<p class="status" id="ledStatus">Status: OFF</p>
<button class="on" onclick="control('led','on')">TURN ON</button>
<button class="off" onclick="control('led','off')">TURN OFF</button>
</div>

<div class="card">
<div class="icon">🌀</div>
<h2>5V DC Fan</h2>
<p class="status" id="fanStatus">Status: OFF</p>
<button class="on" onclick="control('fan','on')">TURN ON</button>
<button class="off" onclick="control('fan','off')">TURN OFF</button>
</div>

<div class="card">
<div class="icon">🚪</div>
<h2>Servo Door Control</h2>

<p class="angle">
<span id="angleValue">0</span>°
</p>

<input type="range" min="0" max="180"
value="0" id="servoSlider"
oninput="updateAngle(this.value)"
onchange="controlServo(this.value)">

<br>

<button class="on" onclick="setServo(90)">OPEN</button>
<button class="off" onclick="setServo(0)">CLOSE</button>
</div>

</div>

<script>

function control(device,state) {

  fetch('/' + device + '?state=' + state)
  .then(response => response.text())
  .then(data => {

    document.getElementById(device + 'Status').innerText =
    'Status: ' + state.toUpperCase();

  });

}

function updateAngle(value) {
  document.getElementById('angleValue').innerText = value;
}

function controlServo(angle) {
  fetch('/servo?angle=' + angle);
}

function setServo(angle) {
  document.getElementById('servoSlider').value = angle;
  updateAngle(angle);
  controlServo(angle);
}

</script>

</body>
</html>
)rawliteral";


void setup() {

  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);

  digitalWrite(LED_PIN, LOW);
  digitalWrite(RELAY_PIN, RELAY_OFF);

  myServo.attach(SERVO_PIN);
  myServo.write(0);

  // Start WiFi hotspot
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("Smart Home Started!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.softAPIP());

  // Main webpage
  server.on("/", []() {
    server.send_P(200, "text/html", webpage);
  });

  // LED control
  server.on("/led", []() {

    String state = server.arg("state");

    if (state == "on") {
      ledState = true;
      digitalWrite(LED_PIN, HIGH);
    }

    else if (state == "off") {
      ledState = false;
      digitalWrite(LED_PIN, LOW);
    }

    server.send(200, "text/plain", "LED Updated");
  });

  // Fan control through relay
  server.on("/fan", []() {

    String state = server.arg("state");

    if (state == "on") {
      fanState = true;
      digitalWrite(RELAY_PIN, RELAY_ON);
    }

    else if (state == "off") {
      fanState = false;
      digitalWrite(RELAY_PIN, RELAY_OFF);
    }

    server.send(200, "text/plain", "Fan Updated");
  });

  // Servo control
  server.on("/servo", []() {

    if (server.hasArg("angle")) {

      servoAngle = constrain(
        server.arg("angle").toInt(), 0, 180
      );

      myServo.write(servoAngle);
    }

    server.send(200, "text/plain", "Servo Updated");
  });

  server.begin();

  Serial.println("Web Server Started!");

}

void loop() {
  server.handleClient();
}
