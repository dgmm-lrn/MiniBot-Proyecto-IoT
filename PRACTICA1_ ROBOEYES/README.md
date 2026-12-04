# Práctica 1 — RoboEyes

## Objetivo

Controlar dos ojos animados en una pantalla OLED SSD1306 de 128×64 mediante la biblioteca FluxGarage RoboEyes. Los estados se seleccionan manualmente desde el Monitor Serial.

## Hardware

- Freenove FNK0085 ESP32-S3-WROOM-1 N8R8.
- OLED I²C SSD1306 de 128×64, módulo de cuatro pines.
- Cables Dupont.

## Conexiones

| OLED | ESP32 según el sketch |
|---|---:|
| VCC | Alimentación compatible con el módulo OLED |
| GND | GND |
| SDA | GPIO5 |
| SCL | GPIO6 |

El sketch llama `Wire.begin(5, 6)` en el orden SDA, SCL. Verificar el voltaje admitido por el módulo y la dirección I²C; se usa `0x3C`.

> **Integración:** GPIO5 y GPIO6 también están asignados a SIOC y VSYNC de la cámara OV3660 en las prácticas Vision/RPS. Esta práctica aislada puede funcionar, pero no se debe conectar cámara y OLED con ese mapa sin reasignar el bus OLED y validar el pinout.

## Software y bibliotecas

- Arduino IDE.
- Paquete de placas ESP32 de Espressif y perfil compatible con la FNK0085.
- `Wire` (incluida en el core).
- `Adafruit GFX Library`.
- `Adafruit SSD1306`.
- `FluxGarage_RoboEyes` desde [FluxGarage/RoboEyes](https://github.com/FluxGarage/RoboEyes).

Instalar las bibliotecas Adafruit y RoboEyes desde el Library Manager o desde sus repositorios. Instalar también las dependencias que indique la versión de RoboEyes elegida.

## Configuración y compilación

1. Abrir el sketch de Roboeyes en Arduino IDE.
2. Instalar las bibliotecas anteriores.
3. Seleccionar la placa ESP32-S3 compatible, el puerto COM y las opciones correspondientes a la placa.
4. Verificar que el OLED esté conectado a GPIO5/GPIO6 y que la dirección sea `0x3C`.
5. Compilar con **Verificar** y cargar con **Subir**.
6. Abrir Monitor Serial a **115200 baudios**.

## Funcionamiento

Al iniciar, se inicializa I²C y la pantalla. RoboEyes se configura a 128×64, 60 FPS, con ojos de ancho 10, alto 30, radio de borde 10 y separación 25 píxeles. El estado inicial es `IDLE`.

Enviar un carácter:

| Comando | Estado | Efecto general |
|---|---|---|
| `1` | IDLE | Expresión neutral, parpadeo e idle |
| `2` | BUSCANDO | Curiosidad y movimiento idle |
| `3` | OBJETO_ENCONTRADO | Expresión feliz y risa |
| `4` | ALERTA | Expresión enojada y parpadeo horizontal |
| `5` | ERROR_ROBOT | Expresión cansada y animación confundida |
| `6` | ESTADO_PROPIO | Ojos cerrados y flicker horizontal/vertical |

Antes de aplicar un estado, `limpiarEfectos()` desactiva efectos anteriores y restablece ánimo/posición para reducir la superposición de animaciones. `loop()` llama continuamente `roboEyes.update()` y lee comandos seriales.

## Limitaciones y diagnóstico

- El código depende de la API de la versión instalada de RoboEyes; cambios de API pueden requerir ajustes.
- Si la pantalla no aparece, comprobar alimentación, GND, SDA/SCL, dirección `0x3C` y compatibilidad del controlador.
- La inicialización queda detenida en un bucle infinito si no se detecta el OLED.
- El sketch es independiente: no recibe resultados de cámara ni de Edge Impulse.
- Para integrarlo con la cámara, reasignar I²C a GPIO libres y actualizar `Wire.begin()`.
