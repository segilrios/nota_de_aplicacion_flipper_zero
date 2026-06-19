# 02_firmware

Esta carpeta contiene el firmware ESP-IDF usado en la prueba de concepto ESP32/ESP32-C3 + WS8856.

## Proyecto principal

El proyecto compilable está en:

```text
firmware_esp32_original/
```

Archivos clave:

- `main/main.c`: firmware principal.
- `main/CMakeLists.txt`: configuración del componente principal.
- `CMakeLists.txt`: configuración raíz ESP-IDF.
- `sdkconfig.defaults`: configuración base.
- `partitions.csv`: particiones del proyecto.
- `requirements.txt`: dependencias Python usadas para dashboard/soporte.

## Funciones implementadas

- UART PC para comunicación con dashboard.
- UART secundaria hacia módulo WS8856.
- Máquina de estados del controlador.
- FreeRTOS con tareas, colas, eventos y temporización.
- GPIO `TX_ARM` activo en bajo para seguridad.
- GPIO `RESET_N` para reinicio del módulo RF.
- LED de estado.
- Escaneo Wi-Fi 2.4 GHz y resumen por canal/RSSI.
- Logs estructurados: `[PC_CMD]`, `[STATE]`, `[STATUS]`, `[RADIO_TX]`, `[RADIO_RX]`, `[ERR]`.

## Compilar para ESP32-C3

Desde una terminal ESP-IDF:

```bash
cd firmware_esp32_original
idf.py set-target esp32c3
idf.py build
idf.py -p COM4 flash monitor
```

Cambiar `COM4` por el puerto real.

## Compilar para ESP32 clásico

```bash
cd firmware_esp32_original
idf.py -B build_esp32 set-target esp32
idf.py -B build_esp32 build
idf.py -B build_esp32 -p COM7 flash monitor
```

## Comandos principales

| Comando | Función |
|---|---|
| `help` | Lista comandos disponibles. |
| `version` | Muestra versión del firmware. |
| `status` | Estado, contadores y seguridad. |
| `radio_ping` | Envía `AT` al módulo RF. |
| `radio_status` | Envía `STATUS` al módulo RF. |
| `scan_start` | Entra a monitor periódico y envía `SCAN START`. |
| `scan_stop` | Detiene monitor y envía `SCAN STOP`. |
| `wifi_scan` | Escanea redes Wi-Fi 2.4 GHz. |
| `wifi_analyze` | Escanea y reporta canales 1-14. |
| `wifi_channels` | Imprime resumen de canales cacheado. |
| `bt_scan` | Escanea BLE si Bluetooth está habilitado. |
| `reset_radio` | Pulso bajo en `RESET_N`. |
| `tx_test <payload>` | Prueba crítica de TX, requiere `TX_ARM`. |
| `stop` | Vuelve a estado base. |

## Estado técnico

Validado: PC/dashboard -> ESP32, máquina de estados, TX_ARM, RESET_N y escaneo Wi-Fi.

Parcial: ESP32 -> WS8856 transmite comandos por UART secundaria.

Pendiente: confirmar retorno WS8856 -> ESP32 mediante `[RADIO_RX]` y verificar el protocolo real del módulo.
