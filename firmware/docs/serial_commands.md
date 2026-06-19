# Protocolo de comandos seriales

| Comando | Función |
|---|---|
| `help` | Lista comandos disponibles |
| `version` | Muestra versión del firmware |
| `status` | Muestra estado, contadores y seguridad |
| `radio_ping` | Envía `AT` al WS8856 |
| `radio_status` | Envía `STATUS` al WS8856 |
| `scan_start` | Entra en monitor periódico y envía `SCAN START` |
| `scan_stop` | Detiene monitor y envía `SCAN STOP` |
| `wifi_scan` | Escanea redes Wi-Fi 2.4 GHz |
| `wifi_analyze` | Escanea y reporta canales 1-14 |
| `wifi_channels` | Imprime resumen de canales cacheado |
| `bt_scan` | Escanea anuncios BLE si Bluetooth está habilitado |
| `reset_radio` | Pulso bajo en `RESET_N` |
| `tx_test <payload>` | Prueba crítica de TX; requiere `TX_ARM` |
| `stop` | Regresa al estado base |

## Logs esperados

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
