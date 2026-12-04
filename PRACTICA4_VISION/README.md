# Práctica 4 — Vision (Edge Impulse)

## Objetivo

Capturar imágenes desde la cámara OV3660 y ejecutar localmente un modelo generado en Edge Impulse para reconocer objetos. La práctica descrita se entrenó para tazas, manzanas y marcadores; se observó precisión limitada.

## Hardware

- Freenove FNK0085 ESP32-S3-WROOM-1 N8R8.
- Cámara OV3660 DVP integrada/conectada a la placa.
- PSRAM de 8 MB habilitada.

No requiere OLED ni servos para ejecutar el sketch entregado.

## Pinout de cámara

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

Este mapa corresponde al perfil Freenove ESP32-S3 CAM usado por el sketch. No cambiar pines sin verificar el esquema de la placa.

## Software, bibliotecas y dependencias

- Arduino IDE.
- Core `esp32` de Espressif. El encabezado del ejemplo indica pruebas con **ESP32 Arduino Core 2.0.4**.
- `esp_camera.h`, incluido en el entorno ESP32 compatible.
- Biblioteca Arduino exportada desde Edge Impulse que contiene:
  - `KatiaPVF-project-1_inferencing.h`
  - `edge-impulse-sdk`
  - DSP/preprocesamiento de imagen y modelo entrenado.
- PSRAM habilitada en las opciones de placa.

El sketch incluye `edge-impulse-sdk/dsp/image/image.hpp`. No basta con instalar una biblioteca genérica: debe importarse el ZIP de despliegue Arduino del proyecto Edge Impulse correspondiente.

## Preparar el modelo en Edge Impulse

1. Crear/abrir el proyecto de Edge Impulse.
2. Cargar imágenes representativas y etiquetarlas con las clases previstas (taza, manzana, marcador, según el dataset de esta práctica).
3. Definir el impulso para entrada de cámara y la tarea adecuada (clasificación o detección de objetos).
4. Entrenar y evaluar con datos de validación independientes.
5. Revisar matriz de confusión, precisión por clase y ejemplos de falsos positivos.
6. En **Deployment**, generar la biblioteca Arduino.
7. Descargar el ZIP e importarlo en Arduino IDE.
8. Confirmar que el encabezado y las etiquetas internas correspondan al modelo esperado.

## Compilación y ejecución

1. Instalar/seleccionar el core ESP32 compatible (el código original menciona 2.0.4).
2. Seleccionar una definición ESP32-S3 adecuada para la placa, Flash de 8 MB y PSRAM OPI habilitada.
3. Importar la biblioteca de Edge Impulse.
4. Abrir `Vision.ino`, seleccionar puerto COM y verificar.
5. Cargar el firmware y abrir Monitor Serial a 115200 baudios.
6. El sketch inicializa la cámara, informa memoria libre y comienza inferencia continua.
7. Presentar objetos frente a la cámara y observar predicciones, confianza, cajas (si aplica) y tiempos.

## Funcionamiento del sketch

- Cámara: JPEG, QVGA (320×240), `jpeg_quality = 10`, un framebuffer en PSRAM.
- Reloj XCLK: 10 MHz.
- Se configura espejo horizontal; para OV3660 se desactiva el volteo vertical.
- Cada ciclo reserva un búfer RGB888 de `320 × 240 × 3` bytes, preferentemente en PSRAM.
- `ei_camera_capture()` obtiene un framebuffer, convierte JPEG a RGB888 y adapta la imagen a las dimensiones de entrada del clasificador.
- `run_classifier()` ejecuta la inferencia.
- Para detección imprime etiqueta, confianza y coordenadas de cajas; para clasificación imprime probabilidad por clase. También imprime anomalía si está habilitada en el modelo.
- Al final libera `snapshot_buf`.

## Limitaciones y diagnóstico

- La calidad de inferencia depende del dataset, iluminación, fondo, distancia, ángulo, oclusiones y balance de clases. La práctica reportó baja precisión.
- El sketch no establece umbral de confianza ni estabiliza resultados entre cuadros.
- Si falla `ei_camera_init()`, el `setup()` imprime error, pero el bucle sigue intentando inferir; conviene detener o reintentar de forma controlada.
- La captura reserva memoria en cada iteración; comprobar PSRAM y liberar buffers en todas las rutas de error.
- El código espera un modelo de sensor cámara (`EI_CLASSIFIER_SENSOR_CAMERA`) y falla en compilación si el artefacto exportado no coincide.
- El tamaño de entrada del modelo debe ser compatible con el preprocesamiento del ejemplo. Revisar `EI_CLASSIFIER_INPUT_WIDTH/HEIGHT` y el tamaño de imagen configurado.
- El uso de `snapshot_buf` como búfer de captura y destino del procesamiento debe validarse con la versión del SDK/exportación; si el preprocesamiento requiere buffers separados, adaptar el ejemplo oficial correspondiente.
- Se indica ESP32 core 2.0.4; actualizar core o SDK puede requerir cambios.
- El sketch no conecta las predicciones con OLED ni servos.
- GPIO5, GPIO6 y GPIO13 entran en conflicto con las conexiones OLED/PanTilt documentadas en otras prácticas.
