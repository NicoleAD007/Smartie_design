# Smartie – enchufe inteligente con ESP32-C3

Enchufe inteligente de 120 VAC: conecta o desconecta un aparato con un pulsador, por voz
(Google Home, SmartThings/Bixby, Alexa vía Sinric Pro) o por Bluetooth; mide su consumo con un
PZEM-004T y abre el relé ante sobrecorriente, tensión fuera de rango o pérdida de la medición.

Universidad Nacional de Colombia, sede Manizales · Nicole Aguilera Díaz

## Versiones en este repositorio

| Carpeta | Qué es | Etiqueta |
|---|---|---|
| [`PoC/`](PoC/) | Prueba de concepto en protoboard (DevKit ESP32-C3) | `poc` |
| [`Final_Estructuras/`](Final_Estructuras/) | Versión final para Estructuras Computacionales: FreeRTOS, código en capas (BSP / app) e instrumentación de pruebas | `final-estructuras` |

Cada carpeta es un proyecto de PlatformIO independiente: en VS Code se abre **la carpeta**
(`PoC` o `Final_Estructuras`), no la raíz del repositorio.

## Antes de compilar

Cada proyecto necesita su propio `include/secrets.h` (Wi-Fi y claves de Sinric Pro).
Se crea copiando `include/secrets.example.h` y llenando los datos. Ese archivo está en
`.gitignore` y no se sube.
