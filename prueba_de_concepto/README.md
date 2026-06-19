# 01_prueba_de_concepto

Esta carpeta contiene todo el material de la prueba de concepto realizada con ESP32/ESP32-C3 + WS8856/CC1352P7.

## Contenido

- `documentacion/`: documentación técnica, manual de usuario, matriz de entrega y evidencias.
- `presentacion/`: presentación final en PDF/PPTX.
- `fotos/`: fotografías del montaje, módulo WS8856, placa ESP32 y dashboard.
- `diagramas/`: arquitectura general, diagrama funcional, árbol de potencia y selección del módulo.
- `dashboard/`: dashboard serial en Python usado para controlar el firmware desde PC.
- `validacion/`: checklists y evidencias de validación de la prueba de concepto.
- `referencias/`: referencias usadas durante la PoC.

## Estado validado

- Comunicación PC -> ESP32 por USB/UART.
- Dashboard serial con selección de puerto, baudrate, consola y resultados Wi-Fi.
- Parser de comandos y máquina de estados en ESP32.
- Control de `RESET_N` y seguridad `TX_ARM`.
- Escaneo Wi-Fi 2.4 GHz con SSID, BSSID, canal, RSSI y autenticación.
- Transmisión de comandos ESP32 -> WS8856 por UART secundaria.

## Pendiente

- Confirmar recepción WS8856 -> ESP32 mediante logs `[RADIO_RX]`.
- Confirmar baudrate, UART activa y set real de comandos del firmware del módulo WS8856.

## Ejecutar dashboard

```bash
python -m pip install -r dashboard/requirements.txt
python dashboard/serial_dashboard.py
```
