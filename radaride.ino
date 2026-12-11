
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

// WiFi credentials
const char* ssid = "RC_CAR";
const char* password = "12345678";

ESP8266WebServer server(80);

// Left motor pins
#define ENA D1
#define IN1 D2
#define IN2 D6

// Right motor pins
#define ENB D5
#define IN3 D7
#define IN4 D0

// Motor speed: 0 to 1023
int motorSpeed = 800;

// Safety timeout
unsigned long lastCommandTime = 0;
const unsigned long timeout = 700;

bool moving = false;

// Stop both motors
void stopCar() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  moving = false;
}

// Forward
void forward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  moving = true;
  lastCommandTime = millis();
}

// Backward
void backward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  moving = true;
  lastCommandTime = millis();
}

// Left turn
void left() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  moving = true;
  lastCommandTime = millis();
}

// Right turn
void right() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);

  moving = true;
  lastCommandTime = millis();
}

// Webpage
const char webpage[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>RC Car Controller</title>

  <style>
    body {
      background: #20252b;
      color: white;
      text-align: center;
      font-family: Arial;
    }

    h2 {
      margin-top: 35px;
    }

    button {
      width: 85px;
      height: 75px;
      margin: 8px;
      border: none;
      border-radius: 15px;
      font-size: 28px;
      color: white;
      background: #2196F3;
      touch-action: none;
      user-select: none;
    }

    .stop {
      background: #e53935;
      font-size: 18px;
    }

    .control {
      margin-top: 35px;
    }

    input {
      width: 80%;
    }

    .speed {
      margin-top: 35px;
    }
  </style>
</head>

<body>

  <h2>🚗 RC CAR CONTROLLER</h2>
  <p>Wi-Fi Remote Control</p>

  <div class="control">

    <div>
      <button id="forward">⬆️</button>
    </div>

    <div>
      <button id="left">⬅️</button>
      <button class="stop" id="stop">STOP</button>
      <button id="right">➡️</button>
    </div>

    <div>
      <button id="backward">⬇️</button>
    </div>

  </div>

  <div class="speed">
    <h3>Speed Control</h3>
    <input type="range" min="0" max="1023"
           value="800" id="speed">
    <p>Speed: <span id="value">800</span></p>
  </div>

  <script>

    let currentDirection = null;
    let heartbeat = null;

    function send(command) {
      fetch('/' + command).catch(() => {});
    }

    function startMove(direction) {
      if (currentDirection === direction) return;

      clearInterval(heartbeat);
      currentDirection = direction;

      send(direction);

      heartbeat = setInterval(() => {
        if (currentDirection) send(currentDirection);
      }, 200);
    }

    function stopMove() {
      if (!currentDirection) return;

      currentDirection = null;
      clearInterval(heartbeat);
      send('S');
    }

    function bindButton(id, direction) {
      const button = document.getElementById(id);

      button.addEventListener('pointerdown', (e) => {
        e.preventDefault();
        button.setPointerCapture(e.pointerId);
        startMove(direction);
      });

      button.addEventListener('pointerup', stopMove);
      button.addEventListener('pointercancel', stopMove);
      button.addEventListener('lostpointercapture', stopMove);
    }

    bindButton('forward', 'F');
    bindButton('backward', 'B');
    bindButton('left', 'L');
    bindButton('right', 'R');

    document.getElementById('stop').onclick = stopMove;

    window.addEventListener('blur', stopMove);
    document.addEventListener('visibilitychange', () => {
      if (document.hidden) stopMove();
    });

    const slider = document.getElementById('speed');
    const value = document.getElementById('value');

    slider.addEventListener('input', () => {
      value.textContent = slider.value;
      fetch('/speed?v=' + slider.value).catch(() => {});
    });

  </script>

</body>
</html>
)rawliteral";

void setup() {

  Serial.begin(115200);

  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);

  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  analogWriteRange(1023);
  analogWriteFreq(1000);

  stopCar();

  // Create WiFi hotspot
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  Serial.println();
  Serial.println("RC Car Started!");
  Serial.print("Connect to WiFi: ");
  Serial.println(ssid);
  Serial.print("Open this IP: ");
  Serial.println(WiFi.softAPIP());

  // Main webpage
  server.on("/", []() {
    server.send_P(200, "text/html", webpage);
  });

  // Movement commands
  server.on("/F", []() {
    forward();
    server.send(200, "text/plain", "Forward");
  });

  server.on("/B", []() {
    backward();
    server.send(200, "text/plain", "Backward");
  });

  server.on("/L", []() {
    left();
    server.send(200, "text/plain", "Left");
  });

  server.on("/R", []() {
    right();
    server.send(200, "text/plain", "Right");
  });

  server.on("/S", []() {
    stopCar();
    server.send(200, "text/plain", "Stopped");
  });

  // Speed control
  server.on("/speed", []() {
    if (server.hasArg("v")) {
      motorSpeed = constrain(server.arg("v").toInt(), 0, 1023);
    }

    server.send(200, "text/plain", "Speed updated");
  });

  server.begin();

  Serial.println("Web server ready!");
}

void loop() {

  server.handleClient();

  // Stop if connection or control signal is lost
  if (moving && millis() - lastCommandTime > timeout) {
    stopCar();
  }
}
