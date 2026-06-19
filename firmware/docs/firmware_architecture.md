# Arquitectura de firmware

El firmware se implementa sobre ESP-IDF y usa FreeRTOS para separar responsabilidades. La idea central es evitar que operaciones de espera, escaneo Wi-Fi o comunicación UART bloqueen la respuesta general del sistema.

## Bloques internos

| Bloque | Función |
|---|---|
| UART_PC | Comunicación serial con dashboard en PC |
| UART_RADIO | Puente serial hacia módulo WS8856 |
| Parser de comandos | Traduce texto serial en eventos de aplicación |
| FSM principal | Administra estados operativos y seguridad |
| Wi-Fi service | Escaneo 2.4 GHz, canales, RSSI y autenticación |
| GPIO safety | Supervisa `TX_ARM`, `RESET_N` y LED de estado |
| app_queue | Cola FreeRTOS para comunicar tareas |

## Estados implementados

```text
INIT
IDLE
RADIO_CONFIG
RADIO_MONITOR
TX_ARMED
TX_TEST_ACTIVE
ERROR
```

## Señales principales

| Señal | Función |
|---|---|
| `TX_ARM` | Botón físico activo en bajo para permitir pruebas críticas |
| `RESET_N` | Reset del módulo RF WS8856 |
| `UART0` | Enlace PC/dashboard ↔ ESP32 |
| `UART1` | Enlace ESP32 ↔ WS8856 |
| `LED_STATUS` | Indicación visual de estado |

## Criterio de seguridad

`tx_test <payload>` solo debe ejecutarse cuando `TX_ARM` está activo. Este bloqueo físico reduce el riesgo de ejecutar pruebas de transmisión por error.
