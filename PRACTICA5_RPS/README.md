# Práctica 5 — RPS (Piedra, Papel o Tijeras)

## Objetivo

Ejecutar en la ESP32-S3 un modelo Edge Impulse para clasificar las señas de piedra, papel o tijeras a partir de imágenes de la cámara OV3660. La práctica reportada presenta precisión limitada.

> El sketch entregado realiza captura e inferencia periódica y muestra las puntuaciones por Serial. No implementa las reglas del juego, animaciones RoboEyes, control Pan/Tilt ni una salida de resultado en OLED.

## Hardware

- Freenove FNK0085 ESP32-S3-WROOM-1 N8R8.
- Cámara OV3660.
- PSRAM de 8 MB habilitada.
- PC para cargar el firmware y observar el Monitor Serial.

## Conexiones de cámara

| Señal | GPIO |
|---|---:|
| SIOD | 4 |
| SIOC | 5 |
| VSYNC | 6 |
| HREF | 7 |
| Y9 | 16 |
| XCLK | 15 |
| Y8 | 17 |
| Y7 | 18 |
| PCLK | 13 |
| Y6 | 12 |
| Y2 | 11 |
| Y5 | 10 |
| Y3 | 9 |
| Y4 | 8 |
| PWDN / RESET | -1 / -1 |

El sketch no define conexiones para display ni servos.

## Software y dependencias

- Arduino IDE.
- Core ESP32 de Espressif, con soporte para ESP32-S3.
- `esp_camera.h`.
- Biblioteca Arduino de Edge Impulse correspondiente al modelo RPS:
  - `KatiaPVF-project-1_inferencing.h`
  - `edge-impulse-sdk`
  - funciones DSP de imagen y `run_classifier()`.
- PSRAM habilitada.

**Importante:** el sketch RPS y el sketch Vision incluyen el mismo encabezado `KatiaPVF-project-1_inferencing.h`. Confirmar que la biblioteca instalada sea el modelo RPS y no el modelo de tazas/manzanas/marcadores. Si se necesitan ambas prácticas, conservar exportaciones separadas y evitar sobrescribir una biblioteca con la otra.

## Preparación del modelo RPS

1. En Edge Impulse crear/abrir el proyecto destinado a RPS.
2. Capturar ejemplos variados de piedra, papel y tijeras con las mismas condiciones aproximadas de cámara que tendrá el dispositivo.
3. Etiquetar cada imagen correctamente.
4. Incluir variación de usuarios, tonos de piel, distancias, fondos, orientación e iluminación.
5. Separar datos de entrenamiento y validación; evitar que imágenes casi idénticas aparezcan en ambos conjuntos.
6. Entrenar el modelo y revisar matriz de confusión y precisión por clase.
7. En Deployment exportar la biblioteca Arduino.
8. Importar el ZIP en Arduino IDE y verificar que sus etiquetas sean las esperadas.

## Compilación y ejecución

1. Configurar un perfil ESP32-S3 compatible con la placa y habilitar PSRAM OPI.
2. Instalar/importar la biblioteca Edge Impulse del modelo RPS.
3. Abrir `RPS.ino`.
4. Seleccionar placa y puerto COM.
5. Pulsar Verificar y luego Subir.
6. Abrir Monitor Serial a 115200 baudios.
7. El sketch informa `Camara OK` o `Error Camara` y ejecuta una inferencia aproximadamente cada segundo.
8. Mostrar una seña frente a la cámara y observar las puntuaciones impresas.

## Funcionamiento

- Captura QQVGA (160×120), JPEG, un framebuffer en PSRAM y calidad JPEG 14.
- XCLK configurado a 10 MHz.
- Configura espejo horizontal, sin volteo vertical, brillo +1, saturación 0 y AE level -3.
- Cada 1000 ms reserva un buffer RGB888 de `160 × 120 × 3` bytes, preferentemente en PSRAM.
- Captura una imagen, convierte JPEG a RGB888, prepara el `signal_t` y llama a `run_classifier()`.
- Imprime tiempos DSP/clasificación y PSRAM libre.
- Imprime probabilidades por clase o cajas delimitadoras, según el tipo de modelo.
- Libera el buffer al terminar.

## Limitaciones y diagnóstico

- Se reportó baja precisión; aumentar diversidad y calidad del dataset y evaluar por clase antes de usarlo como entrada de control.
- No se aplica umbral de confianza, votación temporal ni filtrado de predicciones.
- El sketch no comprueba el resultado de inicialización de cámara para detener la ejecución: imprime error y el bucle continúa intentando capturar.
- No implementa lógica para determinar ganador, empate o secuencia de juego.
- No envía el resultado a la OLED ni mueve servos.
- El buffer de imagen y las dimensiones del modelo deben coincidir con el preprocesamiento del SDK exportado.
- Si `EI_CLASSIFIER_INPUT_WIDTH/HEIGHT` no son 160×120, el código utiliza `crop_and_interpolate_rgb888`; validar el comportamiento con la versión concreta del SDK.
- El encabezado compartido con Vision puede hacer que se ejecute el modelo equivocado si se instala/exporta la biblioteca incorrecta.
- Una caída de alimentación o PSRAM insuficiente puede causar fallos de captura/inferencia.
- Para integrar con OLED y PanTilt se deben resolver los conflictos GPIO: cámara usa GPIO5, GPIO6 y GPIO13, que aparecen asignados a OLED y Tilt en las prácticas previas.
