# Evidencia de validación de la prueba de concepto

Logs observados durante la prueba:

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

## Interpretación

- El dashboard envía comandos al ESP32.
- El ESP32 procesa comandos y cambia estados.
- El puente UART transmite comandos hacia el WS8856.
- El botón `TX_ARM` activa correctamente la capa de seguridad.
- El reset del módulo RF se ejecuta por GPIO.
- El escaneo Wi-Fi 2.4 GHz produce resultados visibles en la interfaz.

## Pendientes

- Confirmar recepción desde WS8856 hacia ESP32 mediante `[RADIO_RX]`.
- Confirmar baudrate real del módulo.
- Confirmar UART activa por defecto del WS8856.
- Confirmar set real de comandos del firmware del módulo.
