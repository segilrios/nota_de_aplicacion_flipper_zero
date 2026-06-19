# Manual de usuario

**Proyecto:** Plataforma ESP32 + WS8856 para monitoreo RF y auditoría 2.4 GHz  
**Estudiante:** Sergio Alejandro Gil Rios  
**Correo:** segilr@unal.edu.co  
**Curso:** Estructuras computacionales

## 1. Requisitos

- Placa ESP32 o ESP32-C3 conectada por USB al computador.
- Módulo WS8856 alimentado a 3.3 V y con GND común con el ESP32.
- Dashboard Python incluido en `02_codigo/firmware_esp32/dashboard/serial_dashboard.py`.
- Python con la dependencia `pyserial` instalada.
- Antena conectada al módulo WS8856 si se realizan pruebas RF autorizadas.

## 2. Conexión recomendada

Para ESP32 clásico:

```text
ESP32 3V3    -> WS8856 VCC
ESP32 GND    -> WS8856 GND
ESP32 GPIO17 -> WS8856 RXD0/RXD1
ESP32 GPIO16 <- WS8856 TXD0/TXD1
ESP32 GPIO27 -> WS8856 RESET_N / NRST
ESP32 GPIO33 -> botón TX_ARM a GND
```

Para ESP32-C3:

```text
ESP32-C3 3V3   -> WS8856 VCC
ESP32-C3 GND   -> WS8856 GND
ESP32-C3 GPIO5 -> WS8856 RXD0/RXD1
ESP32-C3 GPIO4 <- WS8856 TXD0/TXD1
ESP32-C3 GPIO6 -> WS8856 RESET_N / NRST
ESP32-C3 GPIO3 -> botón TX_ARM a GND
```

## 3. Ejecución del dashboard

Desde la carpeta del firmware:

```powershell
python -m pip install -r requirements.txt
python dashboard/serial_dashboard.py
```

Luego:

1. Pulsar `Refresh`.
2. Seleccionar el puerto COM de la placa ESP32.
3. Usar baudrate `115200`.
4. Pulsar `Connect`.
5. Probar `Status`, `Help`, `Ping`, `Radio Status`, `Reset Radio`, `Wi-Fi Scan` y `Analyze Channels`.

## 4. Comandos principales

| Comando | Acción |
|---|---|
| `help` | Lista comandos disponibles. |
| `version` | Muestra la versión del firmware. |
| `status` | Muestra estado, contadores y seguridad. |
| `radio_ping` | Envía `AT` al WS8856. |
| `radio_status` | Envía `STATUS` al WS8856. |
| `scan_start` | Inicia monitor periódico de radio. |
| `scan_stop` | Detiene monitor periódico de radio. |
| `wifi_scan` | Escanea redes Wi-Fi 2.4 GHz. |
| `wifi_analyze` | Escanea y resume canales 1-14. |
| `reset_radio` | Genera pulso bajo en `RESET_N`. |
| `tx_test <payload>` | Prueba crítica de TX; requiere `TX_ARM`. |
| `stop` | Vuelve a estado base. |

## 5. Seguridad operativa

- No alimentar el WS8856 con 5 V si el módulo no lo especifica.
- No transmitir sin antena o carga RF adecuada.
- Usar `TX_ARM` como habilitación física para funciones críticas.
- Realizar pruebas RF solo en entornos autorizados.
