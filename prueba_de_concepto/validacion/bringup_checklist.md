# Checklist de bring-up

## Antes de energizar

- [ ] Revisar continuidad GND entre ESP32 y WS8856.
- [ ] Confirmar que VCC del WS8856 recibe 3.3 V, no 5 V.
- [ ] Verificar cruce UART: TX ESP32 → RX WS8856, RX ESP32 ← TX WS8856.
- [ ] Verificar antena o carga RF adecuada antes de cualquier prueba crítica.
- [ ] Confirmar conexión de `TX_ARM` activo en bajo.
- [ ] Confirmar conexión `RESET_N`.

## Energización

- [ ] Conectar ESP32 por USB.
- [ ] Medir 3.3 V en ESP32.
- [ ] Medir 3.3 V en VCC del WS8856.
- [ ] Verificar que no haya calentamiento anormal.
- [ ] Abrir dashboard a 115200 baudios.

## Firmware/dashboard

- [ ] Ejecutar `status`.
- [ ] Ejecutar `help`.
- [ ] Ejecutar `wifi_scan`.
- [ ] Ejecutar `radio_ping`.
- [ ] Ejecutar `radio_status`.
- [ ] Ejecutar `reset_radio`.
- [ ] Confirmar logs `[PC_CMD]`, `[STATE]`, `[STATUS]`, `[RADIO_TX]`.
- [ ] Confirmar logs `[RADIO_RX]` si el módulo responde.
