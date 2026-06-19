# Plan de pruebas

| ID | Prueba | Procedimiento | Criterio de aceptación | Estado |
|---|---|---|---|---|
| T-01 | Conexión dashboard | Abrir dashboard, seleccionar COM y conectar | Estado `Connected` visible | Pendiente |
| T-02 | Parser comandos | Enviar `status` y `help` | Respuestas estructuradas | Pendiente |
| T-03 | Wi-Fi scan | Ejecutar `wifi_scan` | Tabla con SSID/BSSID/canal/RSSI/auth | Pendiente |
| T-04 | Reset radio | Ejecutar `reset_radio` | Log `[OK] radio reset done` | Pendiente |
| T-05 | UART TX radio | Ejecutar `radio_ping` | Log `[RADIO_TX] AT` | Pendiente |
| T-06 | UART RX radio | Ejecutar `radio_ping` y escuchar respuesta | Log `[RADIO_RX]` | Pendiente |
| T-07 | Seguridad TX_ARM | Intentar `tx_test` sin TX_ARM | Debe bloquearse | Pendiente |
| T-08 | TX armado | Presionar TX_ARM y ejecutar prueba controlada | Entra a `TX_TEST_ACTIVE` solo autorizado | Pendiente |
| T-09 | PCB VBUS | Medir USB-C VBUS | 5 V nominal | Pendiente |
| T-10 | PCB SYS_3V3/RF_3V3 | Medir rieles | 3.3 V estable | Pendiente |
| T-11 | RF SMA | Revisar continuidad/matching | Sin cortos; VNA si disponible | Pendiente |
