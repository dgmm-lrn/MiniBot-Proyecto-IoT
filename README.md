# MiniBot-Proyecto-IoT

Documentación técnica del proyecto MiniBot, desarrollado con **Arduino IDE** sobre una placa **Freenove FNK0085 ESP32-S3-WROOM-1 N8R8**. El repositorio reúne cinco prácticas incrementales: animación de ojos, control desde un dashboard, movimiento Pan/Tilt y dos experimentos de inferencia visual en el borde (Edge AI).

> **Estado de integración:** las cinco prácticas demuestran subsistemas por separado. Los códigos entregados no constituyen todavía un firmware único que conecte cámara, clasificación, servos y OLED. En particular, la práctica 5 únicamente ejecuta inferencia y reporta resultados por Serial; no acciona los servos ni actualiza el display.

## 1. Objetivo y arquitectura

MiniBot busca capturar imágenes con una cámara OV3660, ejecutar un modelo cuantizado/exportado desde Edge Impulse en la ESP32-S3 y asociar el resultado a una animación en un display OLED. El módulo de cámara se proyectó sobre un mecanismo Pan/Tilt de dos grados de libertad.

Arquitectura objetivo:

1. La OV3660 captura una imagen.
2. El firmware convierte/preprocesa la imagen al formato y dimensiones esperados por el modelo.
3. `run_classifier()` ejecuta la inferencia local en la ESP32-S3.
4. Una lógica de aplicación interpreta la clase y su confianza.
5. La aplicación opcionalmente mueve Pan/Tilt y cambia la animación RoboEyes.

Las etapas 4 y 5 no están implementadas en los sketches de inferencia entregados. Deben integrarse explícitamente.

## 2. Hardware

| Componente | Función | Consideraciones |
|---|---|---|
| Freenove FNK0085 ESP32-S3-WROOM-1 N8R8 | Control y ejecución Edge AI | ESP32-S3, 8 MB Flash y 8 MB PSRAM OPI |
| Cámara OV3660 DVP de 8 bits | Captura de imágenes | Conector y señales de cámara de la placa |
| OLED 128×64, controlador SSD1306, I²C de 4 pines | Ojos animados | Dirección usada: `0x3C`; confirmar con escáner I²C |
| 2 servomotores SG90 | Ejes Pan y Tilt | Alimentación externa regulada recomendada |
| Fuente externa para servos | Corriente de los SG90 | Unir GND de fuente y GND de ESP32 |
| Cableado y soporte mecánico | Montaje | Evitar que el cable de cámara limite el recorrido |

### Alimentación y seguridad eléctrica

- No alimentar dos SG90 desde el pin de 3.3 V de la ESP32. Utilizar una fuente regulada apropiada para los servos, dimensionada para la corriente de arranque y bloqueo.
- Conectar el GND de la fuente externa al GND de la placa para compartir referencia de señal.
- Verificar tensión y polaridad antes de conectar. No aplicar 5 V a GPIO.
- Los servos pueden introducir ruido y caídas de tensión; separar la alimentación de potencia de la lógica y añadir desacoplo cerca de los servos si es necesario.
- Confirmar el pinout real de la revisión de la placa y del cableado antes de energizar.

## 3. Mapa de GPIO

### Cámara OV3660 (según los sketches Vision/RPS y el pinout proporcionado)

| Señal | GPIO |
|---|---:|
| SIOD / SDA de cámara | 4 |
| SIOC / SCL de cámara | 5 |
| CSI_VSYNC | 6 |
| CSI_HREF | 7 |
| CSI_Y9 | 16 |
| XCLK | 15 |
| CSI_Y8 | 17 |
| CSI_Y7 | 18 |
| CSI_PCLK | 13 |
| CSI_Y6 | 12 |
| CSI_Y2 | 11 |
| CSI_Y5 | 10 |
| CSI_Y3 | 9 |
| CSI_Y4 | 8 |
| PWDN / RESET | -1 / -1 (no usados en el sketch) |

### OLED y servos (según las prácticas)

| Dispositivo | Señal | GPIO indicado |
|---|---|---:|
| OLED I²C | SDA | 5 |
| OLED I²C | SCL | 6 |
| Servo Pan | señal | 14 |
| Servo Tilt | señal | 13 |

### Conflictos que deben resolverse antes de integrar

El mapa anterior **no es eléctricamente compatible tal como está** para usar todos los módulos simultáneamente:

- GPIO5 es SIOC de la cámara y SDA del OLED.
- GPIO6 es VSYNC de la cámara y SCL del OLED.
- GPIO13 es PCLK de la cámara y señal del servo Tilt.

No se debe conectar todo simultáneamente con esas asignaciones. Para una integración real, conservar los pines de cámara definidos por el diseño de la placa y reasignar OLED a dos GPIO libres compatibles con I²C y Tilt a un GPIO libre apto para PWM/LEDC. Revisar también el pinout, funciones reservadas y restricciones de la placa. Después actualizar `Wire.begin(...)`, `PIN_TILT` y cualquier configuración asociada. No se proponen pines alternativos sin verificar la revisión concreta de la placa.

## 4. Software y herramientas

- **Sistema de desarrollo usado:** Windows 11.
- **IDE:** Arduino IDE.
- **Plataforma:** paquete de placas `esp32` de Espressif, con soporte para ESP32-S3.
- **Modelo de inferencia:** Edge Impulse, exportado como biblioteca Arduino.
- **Herramientas de Edge Impulse:** proyecto, adquisición/etiquetado de imágenes, entrenamiento, evaluación y despliegue de la biblioteca Arduino.
- **Monitor Serial:** diagnóstico y comandos, normalmente a 115200 baudios.

### Bibliotecas utilizadas

| Biblioteca / paquete | Uso | Sketch |
|---|---|---|
| `Wire` | Bus I²C | RoboEyes, Desktop Companion |
| `Adafruit GFX Library` | Primitivas gráficas | RoboEyes, Desktop Companion |
| `Adafruit SSD1306` | Controlador OLED | RoboEyes, Desktop Companion |
| `FluxGarage_RoboEyes` | Animaciones de ojos | RoboEyes, Desktop Companion |
| `WiFi` | Conexión Wi-Fi estación | Desktop Companion |
| `WebServer` | Servidor HTTP local | Desktop Companion |
| `ESP32Servo` | Control de servos | PanTilt |
| `esp_camera.h` | Captura OV3660 | Vision, RPS |
| `edge-impulse-sdk` y DSP de imágenes | Inferencia y preprocesamiento | Vision, RPS |
| `KatiaPVF-project-1_inferencing.h` | Biblioteca generada/exportada de Edge Impulse | Vision, RPS |

`Wire`, `WiFi`, `WebServer`, `esp_camera.h`, `ESP.getFreePsram()` y las funciones de bajo nivel dependen del core ESP32 y su versión. Las bibliotecas Adafruit, RoboEyes y ESP32Servo se instalan por separado desde el Library Manager o desde sus fuentes oficiales.

### Versiones y compatibilidad

El sketch Vision declara haber sido probado con **ESP32 Arduino Core 2.0.4**. Esto no garantiza compatibilidad automática con versiones posteriores. Para reproducir primero el entorno original, utilizar el core 2.0.4 si está disponible para la placa y si la biblioteca de inferencia lo admite. Si se actualiza el core, volver a compilar y validar cámara, PSRAM, temporizadores PWM y memoria.

La biblioteca de Edge Impulse debe corresponder al modelo y a la configuración de despliegue que se desea ejecutar. El nombre de cabecera por sí solo no garantiza que Vision y RPS usen modelos diferentes: ambos sketches incluyen `KatiaPVF-project-1_inferencing.h`. Confirmar que se exportó y copió la biblioteca correcta para cada práctica, o mantener bibliotecas/modelos identificados por separado.

## 5. Estructura sugerida del repositorio

```text
MiniBot-Proyecto-IoT/
├── README.md
├── Roboeyes/
│   ├── README.md
│   └── Roboeyes.ino
├── Desktop_Companion/
│   ├── README.md
│   └── Desktop_Companion.ino
├── Pantilt/
│   ├── README.md
│   └── Pantilt.ino
├── Vision/
│   ├── README.md
│   ├── Vision.ino
│   └── KatiaPVF-project-1_inferencing/   # biblioteca exportada, si se versiona
└── RPS/
    ├── README.md
    ├── RPS.ino
    └── biblioteca de inferencia correspondiente
```

Los nombres de carpetas/archivos son una propuesta documental basada en las cinco fases descritas; adaptar a los nombres reales del repositorio. Cada sketch debe estar en una carpeta con el mismo nombre que el archivo `.ino` para abrirlo directamente en Arduino IDE.

## 6. Preparación de Arduino IDE

1. Instalar Arduino IDE en Windows 11.
2. Añadir el índice de tarjetas de Espressif en **Archivo > Preferencias > URLs adicionales para el Gestor de tarjetas**. Usar la URL oficial vigente de Espressif.
3. Abrir **Herramientas > Placa > Gestor de tarjetas**, buscar `esp32` e instalar la versión seleccionada para el proyecto.
4. Seleccionar una definición de placa ESP32-S3 compatible con la FNK0085. Si no existe una entrada específica, seleccionar la definición ESP32-S3 recomendada por Freenove y configurar Flash/PSRAM de acuerdo con la placa.
5. Conectar la placa por USB y seleccionar el puerto COM correcto.
6. Instalar las bibliotecas requeridas por cada práctica.
7. Para Vision/RPS, importar la biblioteca Arduino descargada desde Edge Impulse mediante **Programa > Incluir biblioteca > Añadir biblioteca .ZIP** (o instalarla de la forma indicada por el paquete exportado).
8. Seleccionar el esquema de particiones y opciones de PSRAM compatibles con el paquete de placa y la biblioteca exportada. No asumir que los nombres exactos de menú son idénticos entre versiones del core.

### Configuración de tools / opciones de placa

Los sketches no proporcionan un archivo de configuración de herramientas reproducible ni fijan todas las opciones del menú. Como punto de partida:

- Placa: perfil ESP32-S3 compatible con Freenove FNK0085.
- Flash: 8 MB.
- PSRAM: habilitada, modo OPI cuando la definición de placa lo exponga.
- Puerto: COM asignado por Windows.
- Upload speed: utilizar un valor estable soportado por la placa/USB; reducirlo si hay errores de carga.
- USB CDC on Boot: habilitarlo si se utiliza el puerto USB nativo y la definición lo requiere para ver Serial.
- Partition Scheme: seleccionar una opción compatible con el tamaño de Flash y la aplicación; respetar los requisitos de la biblioteca Edge Impulse.
- CPU frequency y demás opciones: conservar valores por defecto recomendados por la definición de placa salvo que exista una razón documentada para cambiarlos.

Los nombres/opciones concretos dependen de la versión del core y del perfil de placa. Registrar en el repositorio la versión exacta del core y una captura/lista de **Herramientas** después de validar la compilación.

## 7. Compilación y carga

Para cada práctica:

1. Abrir el `.ino` correspondiente desde Arduino IDE.
2. Verificar que las bibliotecas indicadas estén instaladas.
3. Confirmar la placa, opciones, puerto COM y configuración de PSRAM.
4. Pulsar **Verificar** para compilar.
5. Corregir errores de dependencias o configuración antes de cargar.
6. Poner la placa en modo bootloader si el método de carga lo requiere.
7. Pulsar **Subir**.
8. Abrir el Monitor Serial a 115200 baudios, salvo que el sketch indique otra velocidad.
9. Guardar el log de arranque y resultados como evidencia de reproducción.

Para Vision/RPS, la compilación puede fallar si falta la biblioteca de inferencia, si su modelo no corresponde al sensor/categorías, o si el core ESP32 no es compatible con el SDK exportado.

## 8. Ejecución de las cinco prácticas

| Fase | Qué demuestra | Interacción / salida |
|---|---|---|
| 1. Roboeyes | OLED SSD1306 y estados RoboEyes | Enviar `1` a `6` por Serial |
| 2. Desktop_Companion | Dashboard HTTP que cambia los ojos | Abrir la IP de la ESP32 en un navegador y pulsar un estado |
| 3. Pantilt | Dos ejes SG90 con movimiento gradual y correcciones simuladas | Enviar comandos por Serial |
| 4. Vision | Inferencia de detección/clasificación con OV3660 | Predicciones y tiempos por Serial |
| 5. RPS | Inferencia periódica para señas piedra/papel/tijera | Predicciones y confianza por Serial |

### Práctica 1 — RoboEyes

- Inicializa OLED por I²C en dirección `0x3C`.
- Inicializa RoboEyes a 128×64 y 60 FPS.
- Define geometría de ojos y seis estados.
- `loop()` actualiza la animación y lee un carácter del Monitor Serial.
- Los comandos son `1` IDLE, `2` BUSCANDO, `3` OBJETO_ENCONTRADO, `4` ALERTA, `5` ERROR_ROBOT y `6` ESTADO_PROPIO.

### Práctica 2 — Desktop Companion

- Se conecta a la red Wi-Fi configurada en `WIFI_SSID` y `WIFI_PASSWORD`.
- Inicia un servidor HTTP en el puerto 80.
- Sirve un dashboard HTML/CSS/JavaScript en `/`.
- `POST /state` recibe JSON con un campo `state`; `/status` devuelve el estado actual.
- La página debe abrirse desde un equipo conectado a la misma red y usando la IP impresa en Serial.

**Configuración obligatoria:** sustituir SSID y contraseña por los de la red de pruebas. El código espera una contraseña vacía para la red indicada originalmente; no asumir que una red abierta está disponible. No publicar credenciales reales en el repositorio.

### Práctica 3 — PanTilt

- Conecta Pan a GPIO14 y Tilt a GPIO13 según el sketch.
- Los límites son Pan 35–160°, Tilt 45–160°; centro 90°.
- `moverSuave()` cambia ambos ejes grado a grado con una pausa de 12 ms.
- La corrección simulada utiliza zona muerta de 20 y paso de 2°.
- Los comandos manuales y pruebas se detallan en `Pantilt/README.md`.

### Práctica 4 — Vision

- Inicializa OV3660 con el pinout de cámara.
- Captura JPEG QVGA (320×240), convierte a RGB888 y prepara el búfer para el tamaño de entrada del modelo.
- Ejecuta `run_classifier()` continuamente.
- Imprime cajas delimitadoras si el modelo es de detección de objetos; en otro caso imprime probabilidades por clase. También imprime anomalía cuando el modelo lo incorpora.
- El proyecto de entrenamiento descrito detectaba tazas, manzanas y marcadores, pero se reportó baja precisión.

### Práctica 5 — RPS

- Utiliza el mismo pinout de cámara.
- Configura captura QQVGA (160×120) y ejecuta inferencia cada 1000 ms.
- Reporta tiempos DSP/clasificación, PSRAM libre y puntuaciones por clase o cajas, según el tipo de modelo.
- Se describe como modelo de piedra, papel o tijera, aunque la precisión observada fue baja.
- El sketch no implementa lógica de juego, servos, display ni montaje mecánico.

## 9. Integración pendiente para el MiniBot completo

Para convertir las prácticas en el sistema final se recomienda desarrollar un sketch integrador con módulos claramente separados:

1. Inicialización de cámara, OLED y servos sin conflictos de GPIO.
2. Captura e inferencia no bloqueante o con temporización controlada.
3. Umbral mínimo de confianza y, preferiblemente, varias inferencias consecutivas para confirmar una clase.
4. Tabla de mapeo `etiqueta -> estado RoboEyes -> acción Pan/Tilt`.
5. Actualización del display sin reinicializarlo en cada inferencia.
6. Control de movimiento limitado por topes mecánicos, con posición de reposo y parada ante error.
7. Gestión de memoria: asignar/liberar buffers de forma consistente y comprobar PSRAM.
8. Manejo de fallos de cámara/modelo, pérdida de Wi-Fi (si se usa), y respuestas desconocidas.
9. Separación de tareas/tiempos para que la inferencia no bloquee la actualización de ojos o el control de servos.

Antes de integrar, resolver los conflictos GPIO descritos en la sección 3. También verificar que el montaje de la cámara no obstruya el movimiento, que los servos no transmitan vibración excesiva y que el cableado tenga alivio de tensión.

## 10. Limitaciones conocidas y diagnóstico

### Limitaciones observadas o deducibles de los códigos

- **No existe integración completa:** no hay un sketch que ejecute simultáneamente cámara, modelo, OLED y servos.
- **Conflicto de pines:** cámara/OLED comparten GPIO5 y GPIO6; cámara/servo Tilt comparten GPIO13.
- **Precisión del modelo:** se reporta baja precisión en Vision y RPS. La cuantización no garantiza exactitud; depende del dataset, diversidad, iluminación, encuadre, clases y entrenamiento.
- **Modelo ambiguo:** Vision y RPS incluyen el mismo nombre de cabecera de inferencia. Asegurar que cada práctica use el artefacto correcto.
- **Ausencia de umbral de confianza:** los sketches imprimen probabilidades, pero no aplican una política de aceptación/rechazo.
- **Sin salida funcional de inferencia:** RPS solo imprime resultados; no muestra animación ni controla movimiento.
- **Alimentación de servos:** una fuente insuficiente puede provocar reinicios, ruido o fallos de cámara.
- **Wi-Fi bloqueante:** Desktop Companion espera indefinidamente a que conecte; si el SSID/contraseña son incorrectos, no llega a iniciar el dashboard.
- **Parser JSON básico:** `extraerState()` busca el texto `"state"` y comillas; no es un parser JSON general.
- **HTTP sin autenticación/TLS:** el dashboard está pensado para una red local confiable, no para exponerse a Internet.
- **PanTilt bloqueante:** `moverSuave()` utiliza un bucle y `delay()`, por lo que no atiende otras tareas durante el movimiento.
- **Comandos ambiguos PanTilt:** `a`/`d` se usan como movimiento manual y también `A`/`a` para una prueba; en C++ el carácter distingue mayúsculas, pero la rama `else if (c == 'a')` anterior hace que la prueba A con minúscula nunca se ejecute. Usar `A` para esa prueba o corregir el despacho.
- **Vision no valida correctamente la inicialización:** si falla la cámara, el `setup()` imprime error, pero el `loop()` continúa intentando capturar.
- **Gestión de memoria:** los buffers se asignan y liberan en cada ciclo. Es importante comprobar errores y evitar fragmentación; una estrategia de buffer persistente puede ser más estable.
- **Compatibilidad del SDK:** el ejemplo indica ESP32 core 2.0.4; otras versiones pueden requerir ajustes.
- **OLED:** dirección `0x3C` y pines deben confirmarse en el hardware real.
- **Servo:** los límites por software no sustituyen topes mecánicos ni calibración del montaje.

### Tabla rápida de diagnóstico

| Síntoma | Revisar |
|---|---|
| OLED no detectada | Alimentación, GND, dirección I²C, SDA/SCL y conflicto GPIO |
| Cámara no inicializa | Pinout, flex/conector, PSRAM, perfil de placa y core |
| `Failed to allocate snapshot buffer` | PSRAM habilitada, tamaño de imagen y memoria disponible |
| Clasificación errática | Dataset, luz, distancia, fondo, orientación, etiquetas y umbral |
| Dashboard no abre | SSID/clave, misma LAN, IP Serial, firewall y conexión Wi-Fi |
| ESP32 se reinicia al mover servos | Fuente externa, GND común, corriente y desacoplo |
| Servo vibra o se fuerza | Calibrar centro/límites y revisar montaje mecánico |
| Error al compilar inferencia | Biblioteca Edge Impulse correcta, versión del core y modelo/sensor |

## 11. Recomendaciones de mantenimiento

- Registrar versiones exactas de Arduino IDE, core ESP32, bibliotecas y Edge Impulse SDK.
- Guardar en el repositorio el archivo exportado del modelo o documentar cómo descargar la versión exacta, respetando sus licencias.
- No subir contraseñas Wi-Fi ni credenciales.
- Mantener cada práctica compilable de forma independiente.
- Añadir un sketch integrador separado, sin reemplazar los ejemplos originales.
- Añadir pruebas de precisión con matriz de confusión y conjunto de validación independiente.
- Documentar la asignación final de GPIO y el esquema de alimentación después de resolver conflictos.
- Versionar el dataset/modelo y registrar tamaño de entrada, etiquetas, cuantización, métricas y umbrales.

## 12. Licencias y atribuciones

El código de ejemplo de Edge Impulse incluido en Vision contiene un aviso de licencia MIT; conservar el aviso y las condiciones al redistribuir ese código. Revisar por separado las licencias de RoboEyes, Adafruit, ESP32Servo, el core ESP32 y la biblioteca/modelo exportado de Edge Impulse. La licencia de una biblioteca no necesariamente cubre el dataset ni todos los artefactos del proyecto.

---

**Resumen:** MiniBot-Proyecto-IoT contiene cinco demostraciones útiles de los subsistemas. Para alcanzar el propósito final se requiere resolver el mapa de pines, verificar la biblioteca/modelo de Edge Impulse y desarrollar una capa de integración que conecte las predicciones con RoboEyes y Pan/Tilt.
