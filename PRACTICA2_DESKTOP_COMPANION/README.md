# Práctica 2 — Desktop Companion

## Objetivo

Extender RoboEyes con un dashboard web servido por la ESP32. Los botones envían el estado elegido mediante HTTP y la pantalla OLED cambia de expresión.

## Hardware

- Freenove FNK0085 ESP32-S3-WROOM-1 N8R8.
- OLED SSD1306 I²C de 128×64.
- Red Wi-Fi de 2.4 GHz compatible con la placa.
- PC o teléfono conectado a la misma red local.

## Conexiones

| OLED | ESP32 según el sketch |
|---|---:|
| VCC | Alimentación compatible |
| GND | GND |
| SDA | GPIO5 |
| SCL | GPIO6 |

La conexión OLED es igual a la práctica RoboEyes. No se conectan servos ni cámara en este sketch. GPIO5/GPIO6 colisionan con señales de cámara en la configuración Vision/RPS, por lo que se debe reasignar I²C para una integración simultánea.

## Software y bibliotecas

- Arduino IDE y core ESP32.
- `WiFi` y `WebServer` (incluidas con el core ESP32).
- `Wire`.
- `Adafruit GFX Library`.
- `Adafruit SSD1306`.
- `FluxGarage_RoboEyes`.

## Configuración Wi-Fi

Editar al inicio del sketch:

```cpp
const char* WIFI_SSID = "TU_RED";
const char* WIFI_PASSWORD = "TU_CLAVE";
```

No guardar contraseñas personales en un repositorio público. La contraseña vacía del código original solo sirve si la red de pruebas es abierta.

## Compilación y ejecución

1. Instalar las bibliotecas de la sección anterior.
2. Abrir el `.ino` en Arduino IDE.
3. Seleccionar perfil ESP32-S3 compatible, puerto COM y opciones de placa.
4. Configurar SSID y contraseña.
5. Verificar y cargar.
6. Abrir Monitor Serial a 115200 baudios.
7. Esperar el mensaje de conexión y copiar la dirección IP mostrada.
8. Desde un navegador conectado a la misma red, visitar `http://IP_DE_LA_ESP32/`.
9. Pulsar un botón y observar el cambio de ojos.

## API HTTP

| Método y ruta | Función |
|---|---|
| `GET /` | Entrega el dashboard HTML |
| `POST /state` | Cambia el estado. Cuerpo JSON: `{"state":"music"}` |
| `GET /status` | Devuelve el estado actual |

Estados aceptados: `idle`, `music`, `typing`, `browsing`, `gaming`, `watching`, `error`.

El dashboard está embebido en `PAGE` en memoria Flash (`PROGMEM`). JavaScript usa `fetch()` para enviar el POST y muestra el resultado o error en la página. `server.handleClient()` atiende solicitudes y `eyes.update()` mantiene la animación.

## Limitaciones y diagnóstico

- `conectarWiFi()` espera indefinidamente; con credenciales incorrectas el servidor nunca inicia. Se recomienda añadir timeout y modo de recuperación.
- El servidor HTTP no usa TLS ni autenticación. No exponerlo directamente a Internet ni a redes no confiables.
- `extraerState()` es un parser de texto muy simple, no un parser JSON robusto. Para entradas más complejas usar una biblioteca JSON y validar longitud/contenido.
- El dashboard y la ESP32 deben estar en la misma LAN; aislamiento de clientes Wi-Fi o firewall pueden impedir el acceso.
- La IP puede cambiar entre reinicios; consultar Serial o configurar una reserva DHCP.
- Los endpoints no implementan control de acceso ni protección CSRF.
- El código no integra cámara, inferencia ni servos.
- GPIO5/GPIO6 deben cambiarse si se comparte la placa con la cámara OV3660.
