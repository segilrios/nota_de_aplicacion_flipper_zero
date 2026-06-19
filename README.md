# Plataforma RF Autónoma basada en ESP32-C3

## Descripción general

Este repositorio contiene el diseño de una plataforma embebida compacta para experimentación, transcepción y análisis básico de radiofrecuencia, desarrollada alrededor de un microcontrolador **ESP32-C3**. El sistema integra conectividad **Wi-Fi/BLE en 2.4 GHz**, comunicación **Sub-GHz mediante CC1101**, programación y depuración por **USB-C/UART**, y un **header de expansión NFC** para conexión de un módulo externo.

El proyecto fue desarrollado con enfoque académico y de laboratorio, priorizando el aprendizaje de diseño electrónico profesional, arquitectura de alimentación, ruteo de señales RF, compatibilidad electromagnética, documentación técnica y preparación de archivos de fabricación para PCB.

A diferencia de una plataforma comercial cerrada, este diseño busca servir como base didáctica para estudiar la integración de bloques digitales, RF, alimentación conmutada, protección de entrada, buses de comunicación y criterios de layout en una placa compacta.

---

## Características principales

* Núcleo de control basado en **ESP32-C3**.
* Radio integrada para **Wi-Fi/BLE 2.4 GHz**.
* Transceptor **CC1101** para experimentación Sub-GHz.
* Interfaz **USB-C** para alimentación, programación y consola serial.
* Puente **CP2102N USB-UART**.
* Regulación principal mediante **DC-DC 5 V → 3.3 V**.
* Segmentación de alimentación en:

  * `SYS_3V3`: dominio digital.
  * `RF_3V3`: dominio RF filtrado.
* Protección ESD en entrada USB.
* Red RF de matching y filtrado hacia conector SMA de 50 Ω.
* Header de expansión para módulo NFC externo.
* Diseño orientado a PCB fabricable y documentación técnica reproducible.

---

## Objetivos del proyecto

### Objetivo general

Diseñar una plataforma embebida multiprotocolo para experimentación y análisis de tecnologías inalámbricas, integrando capacidades de comunicación Wi-Fi/BLE, Sub-GHz y expansión NFC sobre una PCB compacta basada en ESP32-C3.

### Objetivos específicos

* Implementar una arquitectura basada en ESP32-C3 como unidad central de procesamiento.
* Integrar un transceptor CC1101 para experimentación en bandas Sub-GHz.
* Incorporar una interfaz USB-C para alimentación, programación y depuración.
* Diseñar una etapa de alimentación estable para bloques digitales y RF.
* Aplicar criterios de integridad de señal, compatibilidad electromagnética y ruteo RF.
* Generar archivos de fabricación, documentación técnica, nota de aplicación y material de presentación.
* Organizar el proyecto en un repositorio reproducible para entrega académica.

---

## Arquitectura funcional

La arquitectura general del sistema se organiza en los siguientes bloques:

```text
USB-C
 │
 ├── Protección ESD
 │
 ├── CP2102N USB-UART
 │       └── Programación, depuración y consola serial
 │
 ├── DC-DC 5 V → 3.3 V
 │       ├── SYS_3V3 → ESP32-C3 / CP2102N
 │       └── RF_3V3  → CC1101 / Header NFC
 │
 └── ESP32-C3
         ├── Wi-Fi / BLE 2.4 GHz
         ├── SPI / GDO → CC1101 → Matching RF → SMA 50 Ω
         └── I2C / IRQ / RST → Header NFC externo
```

---

## Árbol de potencia

El sistema se alimenta desde **USB-C VBUS de 5 V nominales**. A partir de esta entrada se genera el riel principal de 3.3 V mediante un convertidor DC-DC. Luego la alimentación se separa funcionalmente en dos dominios:

```text
USB-C VBUS 5 V
        │
        ▼
Protección ESD / entrada
        │
        ▼
DC-DC 5 V → 3.3 V
        │
        ▼
Nodo 3V3 post-regulación
        │
 ┌──────┴─────────────┐
 │                    │
 ▼                    ▼
SYS_3V3              RF_3V3
Digital              Filtrado RF
 │                    │
 ├── ESP32-C3         ├── CC1101
 └── CP2102N          └── Header NFC
```

La separación entre `SYS_3V3` y `RF_3V3` permite reducir el ruido conducido desde los bloques digitales hacia las etapas sensibles de radiofrecuencia.

---

## Estimación de consumo

La corriente total depende del modo de operación del ESP32-C3, del estado del CC1101 y de los módulos externos conectados. Para dimensionamiento preliminar se considera un escenario conservador:

| Bloque             |          Riel | Corriente estimada | Comentario                              |
| ------------------ | ------------: | -----------------: | --------------------------------------- |
| ESP32-C3           |       SYS_3V3 |         150–250 mA | Depende de Wi-Fi/BLE y procesamiento    |
| CP2102N            | SYS_3V3 / USB |           10–20 mA | Programación y consola serial           |
| CC1101             |        RF_3V3 |           15–35 mA | Depende de RX/TX y potencia configurada |
| Header NFC externo |        RF_3V3 |           Variable | Depende del módulo conectado            |
| Margen de diseño   |         3.3 V |            20–30 % | Recomendado para estabilidad            |

El convertidor DC-DC debe seleccionarse con margen suficiente para soportar picos de corriente y operación simultánea de los subsistemas.

---

## Consideraciones de diseño PCB

El diseño de la PCB considera criterios básicos de integridad de señal y compatibilidad electromagnética:

* Plano de masa continuo para garantizar retornos de corriente de baja inductancia.
* Segmentación funcional entre potencia, digital, USB y RF.
* Separación del convertidor DC-DC respecto a las rutas RF sensibles.
* Desacoplo distribuido cerca de cada circuito integrado.
* Uso de ferritas y filtrado para derivar el riel `RF_3V3`.
* Rutas RF cortas, sin curvas de 90° y orientadas a impedancia controlada.
* Red de matching y filtrado entre el CC1101 y el conector SMA.
* Ubicación compacta de componentes para reducir lazos de corriente.
* Posibilidad de mejora futura mediante via stitching, shielding metálico y PCB multicapa.

---

## Estructura del repositorio

```text
.
├── README.md
├── LICENSE
│
├── docs/
│   ├── application_note/
│   │   ├── Nota_Aplicacion_RF_ESP32_IEEE.pdf
│   │   └── Nota_Aplicacion_RF_ESP32_IEEE.tex
│   │
│   ├── presentation/
│   │   ├── Presentacion_RF_ESP32.pptx
│   │   └── Presentacion_RF_ESP32.pdf
│   │
│   ├── datasheets/
│   │   └── Hojas_Datos_Principales_RF_ESP32.zip
│   │
│   └── references/
│       └── referencias_tecnicas.md
│
├── hardware/
│   ├── altium/
│   │   ├── Flipper.PrjPcb
│   │   ├── Flipper.SchDoc
│   │   ├── Flipper.PcbDoc
│   │   ├── Flipper.BomDoc
│   │   └── Flipper.PrjPcbStructure
│   │
│   ├── manufacturing/
│   │   ├── gerbers.zip
│   │   └── fabrication_notes.md
│   │
│   ├── bom/
│   │   ├── Flipper.xlsx
│   │   └── BOM.csv
│   │
│   └── images/
│       ├── schematic.png
│       ├── pcb_top.png
│       └── pcb_render_3d.png
│
├── firmware/
│   ├── README.md
│   ├── esp-idf/
│   └── examples/
│       ├── wifi_scan/
│       ├── ble_scan/
│       ├── cc1101_spi_test/
│       └── serial_cli_test/
│
├── diagrams/
│   ├── architecture.png
│   ├── power_tree.png
│   └── validation_flow.png
│
└── validation/
    ├── bringup_checklist.md
    ├── test_plan.md
    ├── power_measurements.md
    └── rf_validation_plan.md
```

---

## Documentación incluida

El repositorio está pensado para incluir:

* Nota de aplicación en formato IEEE.
* Presentación técnica del proyecto.
* Diagramas de arquitectura y árbol de potencia.
* Capturas del esquemático.
* Render 3D de la PCB.
* Archivos Altium del proyecto.
* Gerbers para fabricación.
* BOM del sistema.
* Hojas de datos principales de los componentes.
* Plan de validación eléctrica, digital y RF.
* Estructura inicial para firmware ESP-IDF.

---

## Hardware principal

| Bloque         | Componente                | Función                                |
| -------------- | ------------------------- | -------------------------------------- |
| MCU principal  | ESP32-C3                  | Control, Wi-Fi/BLE, firmware principal |
| USB-UART       | CP2102N                   | Programación y consola serial          |
| Sub-GHz        | CC1101                    | Transceptor RF Sub-GHz                 |
| Alimentación   | TPS564201 o equivalente   | Conversión DC-DC 5 V a 3.3 V           |
| Protección USB | USBLC6-2SC6 o equivalente | Protección ESD en líneas USB           |
| RF             | Red LC / matching         | Adaptación y filtrado hacia SMA        |
| Conector RF    | SMA 50 Ω                  | Interfaz de antena externa             |
| Expansión      | Header NFC                | Conexión de módulo NFC externo         |

---

## Firmware

El firmware está pensado para ejecutarse sobre **ESP-IDF** y organizarse por capas:

```text
firmware/
├── main/
│   ├── app_main.c
│   ├── cli.c
│   ├── wifi_ble_scan.c
│   ├── cc1101_driver.c
│   ├── nfc_header_if.c
│   └── system_status.c
│
├── components/
│   ├── bsp/
│   │   ├── bsp_gpio.c
│   │   ├── bsp_spi.c
│   │   └── bsp_uart.c
│   │
│   └── drivers/
│       ├── cc1101/
│       └── console/
│
└── sdkconfig.defaults
```

Comandos CLI propuestos:

```text
help
status
version
wifi scan
ble scan
cc1101 init
cc1101 rx
cc1101 tx_test
nfc status
power status
```

---

## Validación propuesta

La validación del sistema se divide en varias etapas:

### 1. Validación CAD

* Revisión ERC del esquemático.
* Revisión DRC del layout.
* Inspección de planos de masa.
* Verificación de anchos de pista.
* Revisión de rutas RF.
* Revisión de archivos Gerber.

### 2. Validación eléctrica

* Medición de USB-C VBUS.
* Medición de `SYS_3V3`.
* Medición de `RF_3V3`.
* Medición de ripple del DC-DC.
* Medición de consumo en reposo y operación.
* Medición térmica del regulador.

### 3. Validación digital

* Programación por USB-C.
* Prueba de consola serial.
* Prueba UART con CP2102N.
* Prueba SPI con CC1101.
* Prueba de GPIO, reset y boot.

### 4. Validación RF

* Verificación de comunicación con CC1101.
* Prueba de recepción Sub-GHz.
* Medición de adaptación RF con VNA, si está disponible.
* Prueba de continuidad entre red RF y SMA.
* Validación de módulo externo conectado al header NFC.

---

## Estado del proyecto

| Elemento                       | Estado                           |
| ------------------------------ | -------------------------------- |
| Concepto de arquitectura       | Completado                       |
| Esquemático                    | Completado                       |
| Layout PCB                     | Completado                       |
| Render 3D                      | Completado                       |
| BOM preliminar                 | Completado                       |
| Gerbers                        | Generados                        |
| Nota de aplicación IEEE        | Completada                       |
| Presentación técnica           | Completada                       |
| Firmware completo              | Pendiente / en desarrollo        |
| Ensamble físico                | Pendiente o según disponibilidad |
| Validación RF con instrumentos | Pendiente                        |

---

## Uso previsto

Este proyecto está orientado a:

* Laboratorios universitarios.
* Cursos de electrónica, sistemas embebidos y telecomunicaciones.
* Estudio de diseño PCB con bloques RF.
* Experimentación con transceptores Sub-GHz.
* Desarrollo de firmware embebido con ESP32-C3.
* Validación de arquitectura de alimentación y EMC.

---

## Consideraciones éticas y legales

Este sistema debe utilizarse únicamente con fines académicos, experimentales y de laboratorio. Cualquier prueba de transmisión o recepción debe realizarse respetando la normativa local de espectro radioeléctrico, las bandas ISM permitidas y los límites de potencia aplicables.

El proyecto no está orientado a interceptación no autorizada, ataque a sistemas inalámbricos, suplantación de dispositivos ni uso en redes o protocolos sin permiso explícito.

---

## Mejoras futuras

Para una siguiente revisión del hardware se proponen:

* Ajuste de red RF mediante medición con VNA.
* Uso de componentes RF de tolerancia más estricta.
* Implementación de shielding metálico.
* Via stitching alrededor de zonas RF.
* Separación más avanzada de dominios RF y digitales.
* PCB multicapa con stackup controlado.
* Integración directa de frontend NFC en PCB.
* Medición de corriente por subsistema.
* Firmware CLI completo.
* Herramienta de PC para registro y análisis serial.
* Carcasa mecánica impresa en 3D.

---

## Referencias técnicas

Las referencias principales del proyecto incluyen:

* Espressif Systems — ESP32-C3 Datasheet.
* Espressif Systems — ESP32-C3 Hardware Design Guidelines.
* Texas Instruments — CC1101 Low-Power Sub-1 GHz RF Transceiver.
* Silicon Labs — CP2102N USB to UART Bridge.
* Texas Instruments — TPS564201 Synchronous Step-Down Converter.
* STMicroelectronics — USBLC6-2SC6 ESD Protection.
* Documentación de Altium Designer para diseño PCB y reglas de layout.
* Bibliografía de diseño RF, líneas de transmisión e integridad de señal.

---

## Autor

**Sergio Alejandro Gil Ríos**
Universidad Nacional de Colombia
Correo: [segilr@unal.edu.co](mailto:segilr@unal.edu.co)

---

## Licencia

Este proyecto se publica con fines académicos. La licencia específica debe definirse según el alcance de distribución del hardware, documentación y firmware.

Recomendaciones:

* Para documentación: Creative Commons BY-NC-SA.
* Para hardware abierto: CERN-OHL-S o CERN-OHL-W.
* Para firmware: MIT, Apache-2.0 o GPLv3, según el nivel de apertura deseado.
