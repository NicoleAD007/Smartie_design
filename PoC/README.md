# Smartie – Prueba de concepto (PoC)

Primera versión funcional del firmware, probada en protoboard con el DevKit ESP32-C3.
Es la versión que estaba en el repositorio antes de la reorganización (etiqueta `poc`).
La versión final está en [`../Final_Estructuras`](../Final_Estructuras).

## Conexiones de la protoboard

| DevKit ESP32-C3 | Conectado a |
|---|---|
| GPIO4 | Relé: GPIO4 → 1 kΩ → base de un NPN (2N2222/BC547); emisor a GND; colector a IN del módulo |
| GPIO5 / GPIO6 / GPIO7 | LED rojo / verde / azul, cada uno con 220–330 Ω (activos en alto) |
| GPIO10 | Pulsador a 3V3 (pull-down interno) |
| GPIO1 (TX) | RX del PZEM, con 330 Ω en serie |
| GPIO0 (RX) | TX del PZEM por divisor: 10 kΩ en serie y 20 kΩ a GND |
| 5V | VCC del módulo relé y 5 V del PZEM |
| GND | GND común de todo |

El lado de 120 V (relé y PZEM) solo se conecta en el laboratorio y con supervisión.

## Compilar

1. Abrir **esta carpeta** en VS Code con PlatformIO.
2. Copiar `include/secrets.example.h` a `include/secrets.h` y llenar los datos (si no existe el
   ejemplo, crear `secrets.h` con las mismas constantes).
3. Build → Upload → Monitor (115200). Escribir `?` para ver los comandos.
