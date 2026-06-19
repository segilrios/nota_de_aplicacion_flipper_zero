# Entrega final - Plataforma ESP32 + WS8856 para monitoreo RF y auditoría 2.4 GHz

**Estudiante:** Sergio Alejandro Gil Rios  
**Correo:** segilr@unal.edu.co  
**Curso:** Estructuras computacionales

## Estructura de entrega

```text
entrega_final_flipper_rf/
├── 01_documentacion/
│   ├── documentacion_tecnica.md
│   ├── documentacion_tecnica.pdf
│   ├── manual_usuario.md
│   ├── pruebas_y_evidencias.md
│   └── matriz_entrega.md
├── 02_codigo/
│   └── firmware_esp32/
│       ├── main/main.c
│       ├── dashboard/serial_dashboard.py
│       ├── CMakeLists.txt
│       ├── requirements.txt
│       └── README.md
├── 03_anexos/
│   ├── fotos/
│   ├── graficos/
│   └── referencias/
└── 04_presentacion/
    ├── presentacion_final_flipper_rf.pptx
    └── presentacion_final_flipper_rf.pdf
```

## Resumen del proyecto

El proyecto implementa una prueba de concepto tipo laboratorio para integrar un microcontrolador ESP32/ESP32-C3, un módulo WS8856 basado en CC1352P7 y un dashboard serial en PC. El sistema permite enviar comandos desde el computador hacia el firmware embebido, controlar un enlace UART hacia el módulo sub-GHz, ejecutar análisis Wi-Fi/BLE 2.4 GHz desde el ESP32 y bloquear pruebas críticas mediante un botón físico `TX_ARM`.

## Estado de validación

- Dashboard PC -> ESP32: validado por comandos `[PC_CMD]` y respuestas `[STATUS]`.
- ESP32 -> WS8856: validado desde el lado de transmisión por logs `[RADIO_TX]`.
- Botón `TX_ARM`: validado por eventos `[SAFETY] TX_ARM active/released`.
- Wi-Fi 2.4 GHz: implementado mediante `wifi_scan`, `wifi_analyze` y resumen por canal.
- WS8856 -> ESP32: pendiente de cerrar completamente hasta confirmar UART activa, baudrate y comandos reales del firmware WS8856.

## Archivos principales

- Documentación autocontenida: `01_documentacion/documentacion_tecnica.pdf`.
- Código firmware: `02_codigo/firmware_esp32/main/main.c`.
- Dashboard PC: `02_codigo/firmware_esp32/dashboard/serial_dashboard.py`.
- Presentación final: `04_presentacion/presentacion_final_flipper_rf.pdf`.
