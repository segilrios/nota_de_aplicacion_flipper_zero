# ESP32-C3 + WS8856 Serial Controller

Proyecto base para controlar un modulo WS8856/CC1352P7 desde una ESP32-C3 y manejarlo desde un dashboard serial en PC.

## Estado actual

- Firmware ESP-IDF para ESP32-C3 en `main/main.c`.
- Dashboard grafico Python en `dashboard/serial_dashboard.py`.
- Comandos por USB/UART desde PC hacia ESP32-C3.
- Puente UART desde ESP32-C3 hacia WS8856.
- Bloqueo fisico `TX_ARM` para comandos de transmision.
- Reset por GPIO del modulo WS8856.
- Logs estructurados para dashboard: `[STATE]`, `[STATUS]`, `[RADIO_TX]`, `[RADIO_RX]`, `[ERR]`.
- Escaneo Wi-Fi 2.4 GHz con la radio interna del ESP32: redes, canal, RSSI y resumen por canal.

Los comandos reales del WS8856 pueden variar segun el firmware cargado en el modulo. Por ahora el firmware envia comandos ASCII faciles de reemplazar:

- `AT`
- `STATUS`
- `SCAN START`
- `SCAN STOP`
- `TX TEST <payload>`

Diagnostico actual:

- PC/dashboard -> ESP32 funciona si ves `[PC_CMD]` y `[STATUS]`.
- ESP32 -> WS8856 funciona al menos desde el lado de transmision si ves `[RADIO_TX]`.
- WS8856 -> ESP32 solo esta confirmado si ves `[RADIO_RX]`.
- Si `radio_tx` sube pero `radio_rx` no cambia, revisar cruce RX/TX, GND comun, baudrate, UART activa del WS8856 y comandos reales del firmware del modulo.

## Hardware recomendado

Para ESP32-C3:

| Funcion | ESP32-C3 | WS8856 |
|---|---:|---:|
| 3.3 V | 3V3 | VCC |
| Tierra | GND | GND |
| ESP32 TX hacia radio | GPIO5 / UART1 TX | RXD0 o RXD1 |
| ESP32 RX desde radio | GPIO4 / UART1 RX | TXD0 o TXD1 |
| Reset radio | GPIO6 | RESET_N |
| Boton seguridad | GPIO3 a GND | No aplica |
| LED estado | GPIO10 | No aplica |

Para ESP32 clasico:

| Funcion | ESP32 | WS8856 |
|---|---:|---:|
| 3.3 V | 3V3 | VCC |
| Tierra | GND | GND |
| ESP32 TX hacia radio | GPIO17 / UART1 TX | RXD0 o RXD1 |
| ESP32 RX desde radio | GPIO16 / UART1 RX | TXD0 o TXD1 |
| Reset radio | GPIO27 | RESET_N |
| Boton seguridad | GPIO33 a GND | No aplica |
| LED estado | GPIO2 | No aplica |

Notas:

- UART se cruza: TX de ESP32 va a RX del WS8856, RX de ESP32 viene de TX del WS8856.
- Todo debe trabajar a 3.3 V.
- No transmitas sin antena o carga RF adecuada.
- Confirma el UART activo y baudrate real del modulo WS8856.
- En ESP32 clasico evita GPIO6-GPIO11: normalmente estan conectados a la memoria flash del modulo.
- El analisis 2.4 GHz del ESP32 es escaneo Wi-Fi de APs/canales/RSSI. No reemplaza un analizador de espectro SDR para senales no Wi-Fi.

## Compilar y flashear

Desde una terminal ESP-IDF:

```powershell
idf.py set-target esp32c3
idf.py build
idf.py -p COM4 flash
```

Cambia `COM4` por el puerto real de tu placa.

Si `esptool` dice `This chip is ESP32, not ESP32-C3`, entonces el puerto conectado no es una ESP32-C3. Para compilar para ESP32 clasico usa otro build:

```powershell
idf.py -B build_esp32 set-target esp32
idf.py -B build_esp32 build
idf.py -B build_esp32 -p COM7 flash
```

Si tienes un monitor de ESP-IDF usando el directorio `build/`, puedes compilar en un directorio separado:

```powershell
idf.py -B build_codex build
idf.py -B build_codex -p COM4 flash
```

Si ESP-IDF muestra un error como `is currently active in the environment while the project was configured with`, limpia ese directorio de build y vuelve a configurarlo con el entorno actual:

```powershell
idf.py -B build_codex fullclean
idf.py -B build_codex set-target esp32c3
idf.py -B build_codex build
idf.py -B build_codex -p COM4 flash
```

Tambien puedes borrar `build_codex/` manualmente y ejecutar de nuevo `idf.py -B build_codex set-target esp32c3 build`.

## Ejecutar dashboard

```powershell
python -m pip install -r requirements.txt
python dashboard/serial_dashboard.py
```

Flujo recomendado:

1. Abre el dashboard.
2. Pulsa `Refresh`.
3. Selecciona el puerto `COM`.
4. Usa baudrate `115200`.
5. Pulsa `Connect`.
6. Prueba `Status`, `Ping`, `Radio Status` y `Reset Radio`.
7. Usa `Wi-Fi Scan` o `Analyze Channels` para ver redes 2.4 GHz en la pestana Wi-Fi.

El boton `TX Test` solo deberia funcionar si el boton fisico `TX_ARM` esta presionado.

## Comandos seriales

| Comando | Accion |
|---|---|
| `help` | Lista comandos disponibles. |
| `version` | Muestra version del firmware. |
| `status` | Estado de FSM, seguridad y contadores. |
| `radio_ping` | Envia `AT` al WS8856. |
| `radio_status` | Envia `STATUS` al WS8856. |
| `scan_start` | Activa monitor periodico y envia `SCAN START`. |
| `scan_stop` | Detiene monitor y envia `SCAN STOP`. |
| `wifi_scan` | Escanea redes Wi-Fi 2.4 GHz y reporta SSID, BSSID, canal, RSSI y cifrado. |
| `wifi_analyze` | Escanea Wi-Fi y reporta tambien todos los canales 1-14. |
| `reset_radio` | Pulso bajo en `RESET_N`. |
| `tx_test <payload>` | Envia prueba TX si `TX_ARM` esta activo. |
| `stop` | Vuelve a estado base. |

## Siguientes datos que faltan

Para cerrar el proyecto con el WS8856 real hay que confirmar:

- Pinout exacto de tu breakout WS8856.
- UART activa por defecto: UART0 o UART1.
- Baudrate del firmware de fabrica.
- Set de comandos seriales real.
- Banda/frecuencia permitida para tus pruebas.

Cuando tengas el manual de comandos o una captura de consola del WS8856, solo hay que ajustar las funciones `radio_cmd_*` en `main/main.c`.
