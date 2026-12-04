#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>
#include <ESP32Servo.h>

// --- CONFIGURACIÓN WI-FI ---
const char* WIFI_SSID = "iCUCEI";
const char* WIFI_PASSWORD = "";

// --- CONFIGURACIÓN OLED E I2C ---
#define SDA_PIN 5 
#define SCL_PIN 6 
#define OLED_ADDR 0x3C
#define SCREEN_W 128
#define SCREEN_H 64

Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);
RoboEyes<Adafruit_SSD1306> eyes(display);
WebServer server(80);

// --- CONFIGURACIÓN PAN / TILT (SERVOS) ---
Servo pan;
Servo tilt;

const int PIN_PAN = 14; 
const int PIN_TILT = 13;

const int PAN_MIN = 35;
const int PAN_MAX = 160;
const int TILT_MIN = 45;
const int TILT_MAX = 160;

const int PAN_HOME = 90;
const int TILT_HOME = 90;

int panPos = PAN_HOME;
int tiltPos = TILT_HOME;

const int ZONA_MUERTA = 20;
const int PASO_CORRECCION = 2;

// --- GESTIÓN DE ESTADOS ROBOT (OJOS) ---
enum EstadoRobot {
  IDLE, 
  MUSIC, 
  TYPING, 
  BROWSING, 
  GAMING, 
  WATCHING, 
  ERROR_ROBOT
};

EstadoRobot estadoActual = BROWSING;

String nombreEstado() {
  switch (estadoActual) {
    case IDLE: return "idle";
    case MUSIC: return "music";
    case TYPING: return "typing";
    case BROWSING: return "browsing";
    case GAMING: return "gaming";
    case WATCHING: return "watching";
    case ERROR_ROBOT: return "error";
  }
  return "unknown";
}

void limpiarEfectos() {
  eyes.setIdleMode(OFF);
  eyes.setHFlicker(OFF, 0);
  eyes.setVFlicker(OFF, 0);
  eyes.setCuriosity(OFF);
  eyes.setAutoblinker(ON, 3, 2);
  eyes.setPosition(DEFAULT);
}

void aplicarEstado(EstadoRobot e) {
  limpiarEfectos();
  switch (e) {
    case IDLE:
      eyes.setMood(TIRED);
      eyes.setAutoblinker(ON, 5, 2);
      break;
    case MUSIC:
      eyes.setMood(HAPPY);
      eyes.setHFlicker(ON, 2);
      break;
    case TYPING:
      eyes.setMood(DEFAULT);
      eyes.setAutoblinker(ON, 2, 1);
      break;
    case BROWSING:
      eyes.setMood(DEFAULT);
      eyes.setIdleMode(ON, 2, 2);
      break;
    case GAMING:
      eyes.setMood(ANGRY);
      eyes.setCuriosity(ON);
      break;
    case WATCHING:
      eyes.setMood(DEFAULT);
      eyes.setPosition(N);
      break;
    case ERROR_ROBOT:
      eyes.setMood(TIRED);
      eyes.anim_confused();
      break;
  }
}

bool seleccionarEstado(const String& s) {
  if (s == "idle") estadoActual = IDLE;
  else if (s == "music") estadoActual = MUSIC;
  else if (s == "typing") estadoActual = TYPING;
  else if (s == "browsing") estadoActual = BROWSING;
  else if (s == "gaming") estadoActual = GAMING;
  else if (s == "watching") estadoActual = WATCHING;
  else if (s == "error") estadoActual = ERROR_ROBOT;
  else return false;
  
  aplicarEstado(estadoActual);
  Serial.print("Estado -> ");
  Serial.println(s);
  return true;
}

String extraerState(const String& body) {
  int p = body.indexOf("\"state\"");
  if (p < 0) return "";
  int colon = body.indexOf(':', p);
  int q1 = body.indexOf('"', colon + 1);
  int q2 = body.indexOf('"', q1 + 1);
  if (q1 < 0 || q2 < 0) return "";
  return body.substring(q1 + 1, q2);
}

// --- FUNCIONES PAN/TILT ---
void aplicarPosicion() {
  panPos = constrain(panPos, PAN_MIN, PAN_MAX);
  tiltPos = constrain(tiltPos, TILT_MIN, TILT_MAX);
  pan.write(panPos);
  tilt.write(tiltPos);
}

void moverSuave(int p, int t, int pausaMs = 12) {
  p = constrain(p, PAN_MIN, PAN_MAX);
  t = constrain(t, TILT_MIN, TILT_MAX);

  while (panPos != p || tiltPos != t) {
    if (panPos < p) panPos++;
    else if (panPos > p) panPos--;

    if (tiltPos < t) tiltPos++;
    else if (tiltPos > t) tiltPos--;

    aplicarPosicion();
    delay(pausaMs);
  }
}

void corregirPorError(int errorX, int errorY) {
  if (errorX > ZONA_MUERTA) panPos += PASO_CORRECCION;
  if (errorX < -ZONA_MUERTA) panPos -= PASO_CORRECCION;
  
  if (errorY > ZONA_MUERTA) tiltPos -= PASO_CORRECCION;
  if (errorY < -ZONA_MUERTA) tiltPos += PASO_CORRECCION;
  
  aplicarPosicion();
}

void procesarComandoSerie(char c) {
  const int paso = 10;

  // Modos de control manual Pan/Tilt
  if (c == 'c') moverSuave(PAN_HOME, TILT_HOME); // Vuelve al centro de forma suave
  else if (c == 'a') panPos -= paso;  // Derecha
  else if (c == 'd') panPos += paso;  // Izquierda
  else if (c == 'w') tiltPos += paso; // Abajo
  else if (c == 's') tiltPos -= paso; // Arriba
  else if (c == '1') moverSuave(PAN_MIN + 10, TILT_HOME);
  else if (c == '2') moverSuave(PAN_MAX - 10, TILT_HOME);
  else if (c == '3') moverSuave(PAN_HOME, TILT_MAX - 10);
  else if (c == '4') moverSuave(PAN_HOME, TILT_MIN + 10);

  // Pruebas de error simulado de cámara
  else if (c == 'A' || c == 'a') {
    Serial.print("[Prueba A] ");
    corregirPorError(80, 0);
  }
  else if (c == 'B' || c == 'b') {
    Serial.print("[Prueba B] ");
    corregirPorError(-80, 0);
  }
  else if (c == 'C') {
    Serial.print("[Prueba C] ");
    corregirPorError(0, 60);
  }
  else if (c == 'D') {
    Serial.print("[Prueba D] ");
    corregirPorError(0, -60);
  }
  else if (c == 'E' || c == 'e') {
    Serial.print("[Prueba E - Zona Muerta] ");
    corregirPorError(5, -8);
  }

  aplicarPosicion();
}

// --- INTERFAZ WEB DASHBOARD ---
const char PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="es">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>MINIBOT</title>

<style>
* {
  box-sizing: border-box;
}

body {
  font-family: system-ui, sans-serif;
  background: #0c1220;
  color: #fff;
  text-align: center;
  padding: 24px;
  margin: 0;
}

h1 {
  font-size: 28px;
  margin-top: 20px;
}

.grid {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 10px;
  max-width: 520px;
  margin: auto;
}

button {
  padding: 16px 8px;
  border: 0;
  border-radius: 14px;
  font-size: 16px;
  font-weight: 700;
  cursor: pointer;
  background: #24334e;
  color: white;
  transition: background 0.2s;
}

button:active {
  background: #1689a8;
}

button:disabled {
  opacity: 0.6;
  cursor: wait;
}

#s {
  margin: 22px 0;
  color: #66e3ff;
  font-weight: 700;
  min-height: 24px;
}

@media (max-width: 360px) {
  body {
    padding: 14px;
  }
}
</style>
</head>

<body>
<h1>MINIBOT - Estados</h1>

<div id="s" role="status" aria-live="polite">
  Listo
</div>

<div class="grid">
  <button type="button" onclick="st('idle')">Idle</button>
  <button type="button" onclick="st('music')">Music</button>
  <button type="button" onclick="st('typing')">Typing</button>
  <button type="button" onclick="st('browsing')">Browsing</button>
  <button type="button" onclick="st('gaming')">Gaming</button>
  <button type="button" onclick="st('watching')">Watching</button>
  <button type="button" onclick="st('error')">Error</button>
</div>

<script>
window.st = async function(x) {
  const status = document.getElementById('s');
  const buttons = document.querySelectorAll('button');

  buttons.forEach(function(button) {
    button.disabled = true;
  });

  status.textContent = 'Cambiando estado a ' + x + '...';

  try {
    const response = await fetch('/state', {
      method: 'POST',
      headers: {
        'Content-Type': 'application/json'
      },
      body: JSON.stringify({
        state: x
      })
    });

    if (!response.ok) {
      const detail = await response.text();
      throw new Error('HTTP ' + response.status + ': ' + detail);
    }

    const result = await response.json();

    if (result.ok === false) {
      throw new Error('El ESP32 rechazó el estado');
    }

    status.textContent = 'Estado: ' + x;

  } catch (error) {
    console.error('Error al cambiar el estado:', error);
    status.textContent = 'Error: ' + error.message;

  } finally {
    buttons.forEach(function(button) {
      button.disabled = false;
    });
  }
};
</script>

</body>
</html>
)HTML";

// --- RUTAS DEL SERVIDOR WEB ---
void handleRoot() {
  server.send_P(200, "text/html", PAGE);
}

void handleStatus() {
  String json = "{\"state\":\"" + nombreEstado() + "\"}";
  server.send(200, "application/json", json);
}

void handleSetState() {
  String state = extraerState(server.arg("plain"));
  if (!seleccionarEstado(state)) {
    server.send(400, "application/json", "{\"ok\":false}");
    return;
  }
  server.send(200, "application/json", "{\"ok\":true}");
}

void conectarWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Conectando Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// --- SETUP ---
void setup() {
  Serial.begin(115200);
  Wire.begin(SDA_PIN, SCL_PIN);
  
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("ERROR: OLED no encontrada");
    while (true) {}
  }
  
  // Inicialización de servos Pan / Tilt
  pan.attach(PIN_PAN);
  tilt.attach(PIN_TILT);
  panPos = PAN_HOME;
  tiltPos = TILT_HOME;
  aplicarPosicion();

  // Conexión Wi-Fi y configuración de la pantalla OLED (Ojos)
  conectarWiFi();
  eyes.begin(SCREEN_W, SCREEN_H, 60);
  eyes.setWidth(10, 10);
  eyes.setHeight(30, 30);
  eyes.setBorderradius(10, 10);
  eyes.setSpacebetween(25);
  aplicarEstado(estadoActual);

  // Inicialización del Servidor Web
  server.on("/", HTTP_GET, handleRoot);
  server.on("/state", HTTP_POST, handleSetState);
  server.on("/status", HTTP_GET, handleStatus);
  server.begin();
  
  Serial.print("Dashboard disponible en: http://");
  Serial.println(WiFi.localIP());
  Serial.println("Comandos de Pan/Tilt listos en Monitor Serie (w a s d / 1 2 3 4 / A B C D E)");
}

// --- LOOP PRINCIPAL ---
void loop() {
  // Maneja peticiones del Dashboard Web
  server.handleClient();
  
  // Actualiza los animaciones de la pantalla OLED
  eyes.update();

  // Escucha comandos enviados desde el Monitor Serie para controlar Pan/Tilt
  if (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      procesarComandoSerie(c);
      Serial.printf("PAN=%d | TILT=%d\n", panPos, tiltPos);
    }
  }
}