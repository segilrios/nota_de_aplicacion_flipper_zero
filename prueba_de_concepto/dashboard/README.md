# Dashboard serial Python

Dashboard de control para la prueba de concepto ESP32 + WS8856. Permite seleccionar puerto COM, baudrate, conectar, enviar comandos, consultar estado, reiniciar radio, ejecutar escaneo Wi-Fi 2.4 GHz y visualizar logs estructurados.

## Instalación

```bash
python -m pip install -r requirements.txt
```

## Ejecución

```bash
python serial_dashboard.py
```

## Flujo de prueba recomendado

1. Conectar la ESP32 por USB.
2. Pulsar `Refresh`.
3. Seleccionar puerto COM.
4. Usar baudrate `115200`.
5. Pulsar `Connect`.
6. Ejecutar `Status`, `Help`, `Radio Ping`, `Radio Status`, `Wi-Fi Scan` y `Reset Radio`.
7. Verificar logs en consola y resultados Wi-Fi en la pestaña correspondiente.

## Evidencia esperada

- Estado conectado.
- `TX_ARM` visible.
- Tabla Wi-Fi con SSID/BSSID/canal/RSSI/autenticación.
- Logs `[PC_CMD]`, `[STATE]`, `[STATUS]`, `[RADIO_TX]` y, si el módulo responde, `[RADIO_RX]`.
