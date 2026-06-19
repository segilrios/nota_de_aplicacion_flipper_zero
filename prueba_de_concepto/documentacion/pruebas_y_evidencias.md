# Pruebas y evidencias

**Estudiante:** Sergio Alejandro Gil Rios  
**Correo:** segilr@unal.edu.co  
**Curso:** Estructuras computacionales

## 1. Pruebas realizadas

| Prueba | Procedimiento | Resultado |
|---|---|---|
| Conexión dashboard -> ESP32 | Abrir dashboard y enviar `status`. | Validado mediante logs `[PC_CMD]` y `[STATUS]`. |
| Transmisión ESP32 -> WS8856 | Enviar `radio_ping`, `radio_status` o `scan_start`. | Validado mediante logs `[RADIO_TX]`. |
| Seguridad TX_ARM | Presionar botón físico o conectar pin a GND. | Validado mediante `[SAFETY] TX_ARM active`. |
| Reset del módulo RF | Enviar `reset_radio`. | Validado mediante `[INFO] Resetting WS8856` y `[OK] radio reset done`. |
| Escaneo Wi-Fi 2.4 GHz | Ejecutar `wifi_scan` o `wifi_analyze`. | Validado con SSID, BSSID, canal, RSSI y autenticación en el dashboard. |

## 2. Evidencia de logs

```text
[PC_CMD] scan_start
[RADIO_TX] SCAN START
[RADIO_TX] STATUS
[SAFETY] TX_ARM active
[STATE] state=TX_ARMED tx_arm=ACTIVE
[PC_CMD] reset_radio
[INFO] Resetting WS8856
[OK] radio reset done
```

## 3. Evidencia visual

Las fotografías y capturas se encuentran en:

```text
03_anexos/fotos/
03_anexos/graficos/
```

Incluyen el montaje real, la placa ESP32, el módulo WS8856, el dashboard de control y diagramas generados para la exposición.

## 4. Pendientes técnicos

- Confirmar recepción desde WS8856 hacia ESP32 mediante `[RADIO_RX]`.
- Confirmar baudrate real del firmware del WS8856.
- Confirmar UART activa por defecto del módulo.
- Confirmar set de comandos real del firmware de fábrica.
