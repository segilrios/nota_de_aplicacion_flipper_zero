# Firmware

Esta carpeta contiene el firmware ESP-IDF usado en la prueba de concepto ESP32/ESP32-C3 + WS8856.

## Estructura

```text
firmware/
├── esp-idf/        # Proyecto ESP-IDF real de la entrega
│   ├── main/
│   │   ├── main.c
│   │   └── CMakeLists.txt
│   ├── dashboard/ # Dashboard original incluido en la entrega
│   ├── CMakeLists.txt
│   ├── sdkconfig.defaults
│   └── README.md
└── docs/          # Explicación técnica del firmware y comandos
```

## Funciones implementadas

- Consola serial PC ↔ ESP32 por UART0.
- Puente UART secundario ESP32 ↔ WS8856.
- Máquina de estados: `INIT`, `IDLE`, `RADIO_CONFIG`, `RADIO_MONITOR`, `TX_ARMED`, `TX_TEST_ACTIVE`, `ERROR`.
- Tareas FreeRTOS para lectura UART, radio, temporización y FSM.
- Escaneo Wi-Fi 2.4 GHz con SSID, BSSID, canal, RSSI y autenticación.
- GPIO `TX_ARM` activo en bajo para bloquear pruebas críticas de transmisión.
- GPIO `RESET_N` para reinicio del módulo RF.
- Logs estructurados: `[STATE]`, `[STATUS]`, `[RADIO_TX]`, `[RADIO_RX]`, `[WIFI_AP]`, `[WIFI_SUMMARY]`, `[ERR]`.

## Compilar

```bash
cd firmware/esp-idf
idf.py set-target esp32c3
idf.py build
idf.py -p COMx flash monitor
```

Para ESP32 clásico:

```bash
idf.py -B build_esp32 set-target esp32
idf.py -B build_esp32 build
idf.py -B build_esp32 -p COMx flash monitor
```

## Estado de validación

- Validado: dashboard → ESP32, parser de comandos, estados, TX_ARM, RESET_N y Wi-Fi scan.
- Parcial: transmisión ESP32 → WS8856 por UART secundaria.
- Pendiente: confirmar retorno WS8856 → ESP32 mediante logs `[RADIO_RX]`, baudrate real y comandos del firmware del módulo.
