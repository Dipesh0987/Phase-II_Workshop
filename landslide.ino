
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// =====================================
// WIFI ACCESS POINT SETTINGS
// =====================================

const char* ssid = "Landslide";
const char* password = "password";

ESP8266WebServer server(80);

// =====================================
// PIN CONNECTIONS
// =====================================

#define BUZZER_PIN D6
#define LED_PIN D1

#define WATER_PIN D5
#define TILT_PIN D7
#define SOIL_PIN A0

// =====================================
// SENSOR SETTINGS
// =====================================

#define SOIL_WET_THRESHOLD 500

#define WATER_DETECTED LOW
#define TILT_DETECTED HIGH

// =====================================
// SENSOR VARIABLES
// =====================================

int soilValue = 0;
int riskScore = 0;

bool soilWet = false;
bool waterDetected = false;
bool groundTilted = false;

String riskLevel = "SAFE";

// Buzzer variables
unsigned long alarmTime = 0;
bool alarmState = false;

// Serial Monitor timer
unsigned long previousTime = 0;

// =====================================
// MOBILE DASHBOARD HTML
// =====================================

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>Landslide Monitoring System</title>

<style>

body {
  font-family: Arial, sans-serif;
  background: #eef2f5;
  margin: 0;
  text-align: center;
}

.header {
  background: #173b57;
  color: white;
  padding: 20px 10px;
}

.header h2 {
  margin: 5px;
}

.container {
  max-width: 600px;
  margin: auto;
  padding: 12px;
}

.card {
  background: white;
  padding: 20px;
  margin: 12px 0;
  border-radius: 12px;
  box-shadow: 0 2px 7px #ccc;
}

.card h3 {
  color: #444;
  margin-top: 0;
}

.value {
  font-size: 27px;
  font-weight: bold;
  color: #173b57;
}

.safe {
  color: green;
}

.warning {
  color: orange;
}

.danger {
  color: red;
}

#risk {
  font-size: 32px;
  font-weight: bold;
}

.footer {
  padding: 20px;
  color: #666;
  font-size: 13px;
}

</style>

</head>

<body>

<div class="header">

<h2>LANDSLIDE MONITORING SYSTEM</h2>

<p>IoT Based Early Warning System</p>

</div>

<div class="container">

<div class="card">

<h3>Soil Moisture</h3>

<div class="value" id="soil">--</div>

<p id="soilStatus">Loading...</p>

</div>

<div class="card">

<h3>Water Detection</h3>

<div class="value" id="water">--</div>

</div>

<div class="card">

<h3>Ground Tilt Detection</h3>

<div class="value" id="tilt">--</div>

</div>

<div class="card">

<h3>Risk Score</h3>

<div class="value" id="score">--</div>

</div>

<div class="card">

<h3>LANDSLIDE RISK LEVEL</h3>

<div id="risk">--</div>

<p id="message">Checking sensors...</p>

</div>

</div>

<div class="footer">

<p>NodeMCU ESP8266</p>

<p>Live Sensor Monitoring Dashboard</p>

<p>Automatically updates every second</p>

</div>

<script>

function updateData() {

  fetch('/data')

  .then(response => response.json())

  .then(data => {

    document.getElementById("soil").innerHTML =
      data.soil;

    document.getElementById("soilStatus").innerHTML =
      data.soilWet ? "Wet Soil" : "Dry Soil";

    document.getElementById("water").innerHTML =
      data.water ? "DETECTED" : "NOT DETECTED";

    document.getElementById("tilt").innerHTML =
      data.tilt ? "TILTED" : "NORMAL";

    document.getElementById("score").innerHTML =
      data.score;

    let risk = document.getElementById("risk");

    risk.innerHTML = data.risk;

    risk.className = data.risk.toLowerCase();

    if (data.risk == "SAFE") {

      document.getElementById("message").innerHTML =
        "Environmental conditions are normal.";

    }

    else if (data.risk == "WARNING") {

      document.getElementById("message").innerHTML =
        "Warning! Unusual environmental conditions detected.";

    }

    else {

      document.getElementById("message").innerHTML =
        "DANGER! High risk indicators detected. Immediate attention required.";

    }

  })

  .catch(error => {

    document.getElementById("message").innerHTML =
      "Connection lost. Reconnecting...";

  });

}

// Update dashboard every second

setInterval(updateData, 1000);

updateData();

</script>

</body>

</html>

)rawliteral";

// =====================================
// READ SENSORS AND CALCULATE RISK
// =====================================

void readSensors() {

  soilValue = analogRead(SOIL_PIN);

  int waterValue = digitalRead(WATER_PIN);

  int tiltValue = digitalRead(TILT_PIN);

  soilWet = (soilValue < SOIL_WET_THRESHOLD);

  waterDetected = (waterValue == WATER_DETECTED);

  groundTilted = (tiltValue == TILT_DETECTED);

  riskScore = 0;

  if (soilWet) {
    riskScore += 1;
  }

  if (waterDetected) {
    riskScore += 2;
  }

  if (groundTilted) {
    riskScore += 3;
  }

  if (groundTilted || riskScore >= 3) {

    riskLevel = "DANGER";

  }

  else if (riskScore >= 1) {

    riskLevel = "WARNING";

  }

  else {

    riskLevel = "SAFE";

  }

}

// =====================================
// SEND DATA TO MOBILE DASHBOARD
// =====================================

void handleData() {

  String json = "{";

  json += "\"soil\":" + String(soilValue) + ",";

  json += "\"soilWet\":" +
          String(soilWet ? "true" : "false") + ",";

  json += "\"water\":" +
          String(waterDetected ? "true" : "false") + ",";

  json += "\"tilt\":" +
          String(groundTilted ? "true" : "false") + ",";

  json += "\"score\":" + String(riskScore) + ",";

  json += "\"risk\":\"" + riskLevel + "\"";

  json += "}";

  server.send(200, "application/json", json);

}

// =====================================
// LED AND BUZZER CONTROL
// =====================================

void controlAlarm() {

  if (riskLevel == "SAFE") {

    digitalWrite(LED_PIN, LOW);

    digitalWrite(BUZZER_PIN, LOW);

    alarmState = false;

  }

  else {

    digitalWrite(LED_PIN, HIGH);

    int interval;

    if (riskLevel == "WARNING") {

      interval = 1000;

    }

    else {

      interval = 200;

    }

    if (millis() - alarmTime >= interval) {

      alarmTime = millis();

      alarmState = !alarmState;

      digitalWrite(BUZZER_PIN, alarmState);

    }

  }

}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(9600);

  delay(1000);

  // Configure pins

  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(LED_PIN, OUTPUT);

  pinMode(WATER_PIN, INPUT);

  pinMode(TILT_PIN, INPUT);

  digitalWrite(BUZZER_PIN, LOW);

  digitalWrite(LED_PIN, LOW);

  // =====================================
  // START NODEMCU WIFI HOTSPOT
  // =====================================

  WiFi.persistent(false);

  WiFi.mode(WIFI_AP);

  WiFi.setSleepMode(WIFI_NONE_SLEEP);

  bool wifiStarted = WiFi.softAP(ssid, password);

  delay(500);

  // =====================================
  // WIFI DIAGNOSTICS
  // =====================================

  Serial.println();

  Serial.println("========== WIFI DIAGNOSTICS ==========");

  Serial.print("WiFi Started: ");
  Serial.println(wifiStarted ? "YES" : "NO");

  Serial.print("WiFi Status: ");
  Serial.println(WiFi.status());

  Serial.print("WiFi Name: ");
  Serial.println(ssid);

  Serial.print("WiFi Password: ");
  Serial.println(password);

  Serial.print("Access Point IP: ");
  Serial.println(WiFi.softAPIP());

  Serial.print("Connected Devices: ");
  Serial.println(WiFi.softAPgetStationNum());

  Serial.println("======================================");

  // =====================================
  // START WEB SERVER
  // =====================================

  server.on("/", []() {

    server.send_P(200, "text/html", webpage);

  });

  server.on("/data", handleData);

  server.begin();

  Serial.println("Web Server Started!");

  Serial.println("================================");

}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  // Read all sensors

  readSensors();

  // Control LED and buzzer

  controlAlarm();

  // Handle mobile webpage requests

  server.handleClient();

  // Display sensor readings every second

  if (millis() - previousTime >= 1000) {

    previousTime = millis();

    Serial.println();

    Serial.println("------ SENSOR READINGS ------");

    Serial.print("Soil Moisture: ");
    Serial.println(soilValue);

    Serial.print("Water Detected: ");
    Serial.println(waterDetected ? "YES" : "NO");

    Serial.print("Ground Tilted: ");
    Serial.println(groundTilted ? "YES" : "NO");

    Serial.print("Risk Score: ");
    Serial.println(riskScore);

    Serial.print("Risk Level: ");
    Serial.println(riskLevel);

    Serial.print("Connected Devices: ");
    Serial.println(WiFi.softAPgetStationNum());

    Serial.println("-----------------------------");

  }

}
