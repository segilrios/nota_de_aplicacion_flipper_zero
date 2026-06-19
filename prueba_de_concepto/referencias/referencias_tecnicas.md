# Referencias tecnicas y anexos

## Hojas de datos y documentacion tecnica

1. Espressif Systems - ESP32-C3 Series Datasheet: https://www.espressif.com/sites/default/files/documentation/esp32-c3_datasheet_en.pdf
2. Espressif Systems - ESP-IDF UART Driver Programming Guide: https://docs.espressif.com/projects/esp-idf/en/stable/esp32c3/api-reference/peripherals/uart.html
3. Texas Instruments - CC1352P7 SimpleLink High-Performance Multi-Band Wireless MCU Datasheet: https://www.ti.com/lit/ds/symlink/cc1352p7.pdf
4. pySerial documentation: https://pyserial.readthedocs.io/

## Repositorios / software usado

- ESP-IDF: entorno oficial de desarrollo para ESP32.
- Python + pySerial: dashboard serial del PC.
- Tkinter: interfaz grafica simple incluida en Python.

## Anexos incluidos

- `propuesta_original_esp32_freertos_rf.pdf`: propuesta inicial del sistema con FreeRTOS, UART, FSM, RF sub-GHz y monitoreo 2.4 GHz.
- `../fotos/montaje_esp32_ws8856.jpg`: evidencia visual del montaje.
- `../fotos/puerto_com_windows_ch340.png`: evidencia del puerto COM.
- `../fotos/control_rf_prueba_pasiva.jpg`: posible fuente RF pasiva para validacion, segun frecuencia real.

## Observacion sobre uso responsable

El sistema debe usarse solo en bandas, potencias y entornos permitidos. Las funciones de transmision quedan bloqueadas por `TX_ARM` y deben probarse unicamente con antena/carga adecuada y dispositivos propios o autorizados.
