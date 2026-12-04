#include <ESP32Servo.h>

Servo pan;
Servo tilt;

const int PIN_PAN = 14;  //Verde
const int PIN_TILT = 13; //Blanco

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

//Función de corrección por error simulado de cámara
void corregirPorError(int errorX, int errorY) {
  if (errorX > ZONA_MUERTA) panPos += PASO_CORRECCION;
  if (errorX < -ZONA_MUERTA) panPos -= PASO_CORRECCION;
  if (errorY > ZONA_MUERTA) tiltPos -= PASO_CORRECCION;
  if (errorY < -ZONA_MUERTA) tiltPos += PASO_CORRECCION;
  
  aplicarPosicion();
}

void procesar(char c) {
  const int paso = 5;

  // Manual / Modos preexistentes
  if (c == 'c') moverSuave(PAN_HOME, TILT_HOME); // Vuelve al centro de forma suave
  else if (c == 'a') panPos -= paso;  // Derecha
  else if (c == 'd') panPos += paso;  // Izquierda
  else if (c == 'w') tiltPos += paso; // Abajo
  else if (c == 's') tiltPos -= paso; // Arriba
  else if (c == '1') moverSuave(PAN_MIN + 10, TILT_HOME);
  else if (c == '2') moverSuave(PAN_MAX - 10, TILT_HOME);
  else if (c == '3') moverSuave(PAN_HOME, TILT_MAX - 10);
  else if (c == '4') moverSuave(PAN_HOME, TILT_MIN + 10);

 // Error Simulado - manual
  else if (c == 'A' || c == 'a') { // Caso A: Objeto muy a la derecha (+80, 0)
    Serial.print("[Prueba A] ");
    corregirPorError(80, 0);
  }
  else if (c == 'B' || c == 'b') { // Caso B: Objeto muy a la izquierda (-80, 0)
    Serial.print("[Prueba B] ");
    corregirPorError(-80, 0);
  }
  else if (c == 'C') { // Caso C: Objeto (+60 en Y)
    Serial.print("[Prueba C] ");
    corregirPorError(0, 60);
  }
  else if (c == 'D') { // Caso D: Objeto (-60 en Y)
    Serial.print("[Prueba D] ");
    corregirPorError(0, -60);
  }
  else if (c == 'E' || c == 'e') { // Caso E: Dentro de la zona muerta (+5, -8)
    Serial.print("[Prueba E - Zona Muerta] ");
    corregirPorError(5, -8);
  }

  aplicarPosicion();
}

void setup() {
  Serial.begin(115200);
  pan.attach(PIN_PAN);
  tilt.attach(PIN_TILT);
  
  // Posición inicial segura
  panPos = PAN_HOME;
  tiltPos = TILT_HOME;
  aplicarPosicion();

  Serial.println("--- Pan/Tilt Listo ---");
  Serial.println("Comandos manuales: c a d w s 1 2 3 4");
  Serial.println("Pruebas de error: A, B, C, D, E");
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    
    // Ignora saltos de línea enviadas por el monitor serie
    if (c != '\n' && c != '\r') {
      procesar(c);
      Serial.printf("PAN=%d | TILT=%d\n", panPos, tiltPos);
    }
  }
}