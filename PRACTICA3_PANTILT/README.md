# Práctica 3 — PanTilt

## Objetivo

Controlar dos servomotores SG90 para obtener dos grados de libertad: giro horizontal (Pan) e inclinación vertical (Tilt). Incluye control manual, posiciones predefinidas y pruebas de corrección ante errores simulados de posición.

## Hardware

- Freenove FNK0085 ESP32-S3-WROOM-1 N8R8.
- 2 servomotores SG90.
- Fuente externa regulada para servos.
- Soporte Pan/Tilt y cableado.

## Conexiones

| Servo | Cable habitual | Conexión |
|---|---|---|
| Pan | Señal (verde, según el montaje descrito) | GPIO14 |
| Tilt | Señal (blanco, según el montaje descrito) | GPIO13 |
| Ambos | V+ | Fuente externa adecuada para SG90 |
| Ambos | GND | GND de fuente externa |
| Referencia | GND común | GND de fuente unido a GND ESP32 |

Los colores pueden variar según el fabricante: confirmar señal, V+ y GND con la ficha del servo. No alimentar los servos desde 3.3 V de la ESP32. Unir las tierras para que la señal PWM tenga referencia común.

> **Conflicto de integración:** GPIO13 también es PCLK de la cámara OV3660 en Vision/RPS. El Tilt debe migrarse a un GPIO libre compatible con PWM antes de usar cámara y PanTilt simultáneamente.

## Software y dependencias

- Arduino IDE.
- Core ESP32 de Espressif.
- Biblioteca `ESP32Servo` (instalar desde Library Manager o fuente oficial).

## Compilación y reproducción

1. Conectar los servos con la alimentación apagada.
2. Revisar polaridad, GND común y recorrido mecánico.
3. Abrir el sketch `Pantilt.ino`.
4. Instalar `ESP32Servo`.
5. Seleccionar placa ESP32-S3 compatible y puerto COM.
6. Verificar, cargar y abrir Monitor Serial a 115200 baudios.
7. Probar primero movimientos pequeños y comprobar que el mecanismo no llegue a topes físicos.

## Parámetros

- Pan: límites 35°–160°; posición inicial 90°.
- Tilt: límites 45°–160°; posición inicial 90°.
- Zona muerta simulada: 20 unidades.
- Paso de corrección: 2°.
- Movimiento gradual: 1° por iteración, pausa predeterminada 12 ms.

Los ángulos solicitados a `Servo.write()` son valores de consigna, no mediciones reales de posición. El SG90 no proporciona realimentación al sketch.

## Comandos del Monitor Serial

| Comando | Acción |
|---|---|
| `c` | Regresa suavemente al centro |
| `a` | Reduce Pan en 5° |
| `d` | Aumenta Pan en 5° |
| `w` | Aumenta Tilt en 5° |
| `s` | Reduce Tilt en 5° |
| `1` | Pan cerca del mínimo |
| `2` | Pan cerca del máximo |
| `3` | Tilt cerca del máximo |
| `4` | Tilt cerca del mínimo |
| `A` | Prueba de error X positivo |
| `B` | Prueba de error X negativo |
| `C` | Prueba de error Y positivo |
| `D` | Prueba de error Y negativo |
| `E` | Prueba dentro de zona muerta |

**Nota sobre el código entregado:** la rama manual `else if (c == 'a')` aparece antes de la rama de prueba `(c == 'A' || c == 'a')`. Por ello, `a` ejecuta el movimiento manual y no la prueba A. Usar `A` mayúscula para la prueba o corregir el orden/teclas de las condiciones.

## Funcionamiento interno

`aplicarPosicion()` limita las consignas y envía los valores a los servos. `moverSuave()` incrementa o decrementa ambas posiciones grado a grado hasta alcanzar el objetivo. `corregirPorError()` aplica un paso de 2° solo si el error supera la zona muerta. Las pruebas A–E simulan errores; no existe una cámara ni un algoritmo de seguimiento conectado a esta práctica.

## Limitaciones y diagnóstico

- No hay realimentación angular; el código supone que el servo alcanzó la consigna.
- Los límites deben calibrarse para el soporte real y no sustituyen topes mecánicos.
- `moverSuave()` usa un bucle bloqueante y `delay()`, por lo que no es adecuado sin cambios para un firmware concurrente de inferencia y display.
- Una fuente débil puede causar reinicios o movimientos erráticos. Usar alimentación externa y GND común.
- Evitar mantener el servo presionando un tope mecánico.
- GPIO13 entra en conflicto con PCLK de la cámara.
- El sketch no monta ni configura cámara, OLED o modelo Edge Impulse.
