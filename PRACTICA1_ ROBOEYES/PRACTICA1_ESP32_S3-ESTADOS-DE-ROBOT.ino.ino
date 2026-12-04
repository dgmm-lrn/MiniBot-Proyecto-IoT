#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <FluxGarage_RoboEyes.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
RoboEyes<Adafruit_SSD1306> roboEyes(display);

// Estados del minibot
enum EstadoRobot {
  IDLE,
  BUSCANDO,
  OBJETO_ENCONTRADO,
  ALERTA,
  ERROR_ROBOT,
  ESTADO_PROPIO
};

EstadoRobot estadoActual = IDLE;

// Función para limpiar efectos activos antes de cambiar de estado
void limpiarEfectos() {
  roboEyes.setIdleMode(OFF, 2, 2);
  roboEyes.setHFlicker(OFF, 0);
  roboEyes.setVFlicker(OFF, 0);
  roboEyes.setCuriosity(OFF);
  roboEyes.setMood(DEFAULT);
  roboEyes.setPosition(DEFAULT);
  roboEyes.open(); 
}

// Actualiza estados
void mostrarEstado(EstadoRobot estado) {
  
  limpiarEfectos(); // Limpia el estado anterior para no traslapar efectos

  switch (estado) {
    case IDLE:
      roboEyes.setMood(DEFAULT);
      roboEyes.setAutoblinker(ON, 3, 2);
      roboEyes.setIdleMode(ON, 2, 2);
      Serial.println("- IDLE - ");
      break;

    case BUSCANDO:
      roboEyes.setMood(DEFAULT);
      roboEyes.setCuriosity(ON);
      roboEyes.setIdleMode(ON, 1, 1);      
      Serial.println("- BUSCANDO - ");
      break;

    case OBJETO_ENCONTRADO:
      roboEyes.setMood(HAPPY);
      roboEyes.setPosition(DEFAULT);
      roboEyes.anim_laugh();
      Serial.println("- OBJETO DETECTADO :D - ");
      break;

    case ALERTA:
      roboEyes.setMood(ANGRY);
      roboEyes.setHFlicker(ON, 2);
      Serial.println("- ¡ A L E R T A ! - ");
      break;

    case ERROR_ROBOT:
      roboEyes.setMood(TIRED);
      roboEyes.anim_confused();
      Serial.println("ERROR-ERROR-ERROR-ERROR-ERROR-ERROR-ERROR");
      break;

    case ESTADO_PROPIO:
      roboEyes.setMood(TIRED);
      roboEyes.close();            
      roboEyes.setHFlicker(ON, 3); 
      roboEyes.setVFlicker(ON, 3); 
      Serial.println(" - . . . FRIO . . . - ");
      break;
  }
}

void leerComandoSerial() {
  if (!Serial.available()) return;
  
  char comando = Serial.read();
  switch (comando) {
    case '1': estadoActual = IDLE;              break;
    case '2': estadoActual = BUSCANDO;          break;
    case '3': estadoActual = OBJETO_ENCONTRADO; break;
    case '4': estadoActual = ALERTA;            break;
    case '5': estadoActual = ERROR_ROBOT;       break;
    case '6': estadoActual = ESTADO_PROPIO;     break;
    default: return; 
  }
  
  mostrarEstado(estadoActual);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(5, 6); //SDA,SCL

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("Error: No se detectó la pantalla OLED");
    while (true) {}
  }

  // Inicialización de RoboEyes
  roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 60);

  //GEOMETRIA PERSONALIZADA
  roboEyes.setWidth(10, 10);
  roboEyes.setHeight(30, 30);
  roboEyes.setBorderradius(10, 10);
  roboEyes.setSpacebetween(25);  

  Serial.println("=== MENÚ DE ESTADOS ===");
  Serial.println("1 = IDLE");             
  Serial.println("2 = BUSCANDO");
  Serial.println("3 = OBJETO_ENCONTRADO");
  Serial.println("4 = ALERTA");
  Serial.println("5 = ERROR_ROBOT");
  Serial.println("6 = ESTADO_PROPIO");

  // Mostrar estado inicial
  mostrarEstado(IDLE);
}

void loop() {
  roboEyes.update();      
  leerComandoSerial();    
}