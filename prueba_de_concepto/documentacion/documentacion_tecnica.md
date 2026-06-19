# Documentación técnica del proyecto

# Plataforma ESP32 + WS8856 para monitoreo RF y auditoría 2.4 GHz

**Estudiante:** Sergio Alejandro Gil Rios  
**Correo institucional:** segilr@unal.edu.co  
**Curso:** Estructuras computacionales  
**Versión de entrega:** 1.2

## 1. Descripción en lenguaje natural

El proyecto consiste en una plataforma de laboratorio para observar y controlar funciones de radiofrecuencia usando un ESP32/ESP32-C3 como controlador embebido y un módulo WS8856 basado en CC1352P7 como interfaz sub-GHz. El computador actúa como estación de control mediante un dashboard serial. Desde el dashboard se envían comandos al ESP32, el ESP32 ejecuta funciones internas de análisis 2.4 GHz y también actúa como puente UART hacia el módulo sub-GHz.

La aplicación principal es educativa y de validación técnica: permite estudiar comunicación UART, FreeRTOS, control de periféricos, máquinas de estados, escaneo Wi-Fi/BLE, seguridad operacional mediante botón físico y diagnóstico de un módulo RF externo. El sistema no está orientado a ataques ni a interferencia de redes; las pruebas de transmisión quedan bloqueadas por `TX_ARM` y deben realizarse solo en entornos autorizados.

## 2. Necesidad que aborda

En proyectos RF es común mezclar varios problemas al mismo tiempo: cableado, alimentación, protocolos seriales, comandos del módulo, estado del firmware y evidencias de prueba. Esta plataforma separa esas capas para poder diagnosticar cada una:

- Comunicación PC -> ESP32 por USB/UART.
- Comunicación ESP32 -> WS8856 por UART secundaria.
- Análisis 2.4 GHz usando la radio interna del ESP32.
- Control de seguridad física para funciones críticas.
- Registro de eventos mediante logs estructurados.

## 3. Módulo WS8856 y justificación de selección

El módulo WS8856 es la pieza sub-GHz del proyecto. Su papel es complementar al ESP32, que ya resuelve la parte de control embebido y el análisis de 2.4 GHz. En otras palabras, el ESP32 aporta procesamiento, conectividad y escaneo Wi-Fi, mientras que el WS8856 extiende la plataforma hacia el trabajo con radio sub-GHz.

### ¿Por qué se escogió este módulo?

- **Complementariedad funcional:** permite que la plataforma cubra dos frentes RF: 2.4 GHz con el ESP32 y sub-GHz con el WS8856.
- **Integración práctica:** expone alimentación, tierra, líneas UART, reset y pines DIO, lo que facilita una prueba de concepto rápida.
- **Valor educativo:** obliga a resolver problemas reales de integración hardware/firmware, cableado, nivel lógico, protocolo serial y depuración.
- **Escalabilidad:** al basarse en una familia conocida, facilita futuras mejoras, cambio de firmware o migración a una PCB propia.
- **Montaje con antena externa:** el conector de antena hace más clara la separación entre la sección lógica y la sección RF del sistema.

![Módulo WS8856 usado en el proyecto](../03_anexos/fotos/modulo_ws8856.jpg){ width=50% }

## 4. ¿Qué es FreeRTOS y por qué se usa?

FreeRTOS es un sistema operativo de tiempo real ligero para sistemas embebidos. En este proyecto se utiliza para organizar el firmware del ESP32 en tareas independientes: lectura de comandos desde el dashboard, comunicación UART con el WS8856, escaneo Wi-Fi 2.4 GHz, supervisión del botón `TX_ARM`, control del LED y ejecución de la máquina de estados.

Se usa porque el sistema debe atender varios procesos sin que una función bloquee a las demás. Por ejemplo, un escaneo Wi-Fi o una espera de UART no debería impedir que el firmware responda a comandos del usuario o a eventos de seguridad. Mediante tareas, colas, eventos y temporizadores, FreeRTOS permite construir una arquitectura más modular, estable y fácil de depurar.

## 5. Arquitectura general del sistema

![Arquitectura general del sistema](../03_anexos/graficos/arquitectura_general.png){ width=95% }

La arquitectura resultante separa con claridad las funciones:

- **Dashboard en PC:** supervisa, envía comandos y muestra evidencias.
- **ESP32 / ESP32-C3:** ejecuta el firmware, controla la lógica del sistema y gestiona Wi-Fi 2.4 GHz.
- **WS8856:** se usa como frente RF sub-GHz bajo control serial.
- **Señales auxiliares:** `TX_ARM`, `RESET_N` y `LED_STATUS` fortalecen el control operativo del prototipo.

## 6. Diagrama de bloques funcional

![Diagrama de bloques funcional](../03_anexos/graficos/diagrama_bloques.png){ width=95% }

Los bloques principales del sistema son:

- Parser de comandos seriales.
- Máquina de estados del controlador.
- Servicio Wi-Fi/BLE del ESP32.
- UART secundaria para el módulo RF.
- GPIO de seguridad, reset e indicación visual.

## 7. Árbol de potencia

![Árbol de potencia](../03_anexos/graficos/arbol_potencia.png){ width=95% }

Consideraciones de potencia relevantes:

- Todo el bus lógico trabaja a **3.3 V**.
- Se debe compartir **GND** entre ESP32 y WS8856.
- El WS8856 **no debe alimentarse con 5 V** si el módulo no lo especifica.
- No se debe transmitir sin antena o carga RF adecuada.
- Si el consumo del WS8856 supera la capacidad del regulador de la placa ESP32, se recomienda un regulador 3.3 V externo con tierra común.

## 8. Prueba de concepto y montaje experimental

La entrega se desarrolló como **prototipo modular**, no como PCB final. Por ello, en lugar de un apartado centrado en esquemático/PCB/render 3D, la evidencia principal se concentra en el montaje real, el cableado y la validación por software.

### 8.1 Montaje general

![Montaje experimental del sistema](../03_anexos/fotos/montaje_prototipo.jpg){ width=75% }

En el montaje se observa:

- La placa ESP32 usada como controlador principal.
- El breakout del módulo WS8856 con antena externa.
- El cableado para alimentación, tierra, UART y señales auxiliares.
- La naturaleza modular del prototipo, adecuada para depurar antes de una versión PCB.

### 8.2 Tarjeta ESP32 usada en la integración

![Placa ESP32 usada durante las pruebas](../03_anexos/fotos/placa_esp32.jpg){ width=45% }

Esta tarjeta se emplea como núcleo de control y como motor del análisis Wi-Fi 2.4 GHz.

## 9. Conexión eléctrica recomendada

### ESP32-C3

| Función | ESP32-C3 | WS8856 |
|---|---:|---:|
| Alimentación | 3V3 | VCC |
| Tierra | GND | GND |
| TX hacia radio | GPIO5 / UART1 TX | RXD0/RXD1 |
| RX desde radio | GPIO4 / UART1 RX | TXD0/TXD1 |
| Reset radio | GPIO6 | RESET_N / NRST |
| Botón seguridad | GPIO3 a GND | No aplica |
| LED estado | GPIO10 | No aplica |

### ESP32 clásico

| Función | ESP32 | WS8856 |
|---|---:|---:|
| Alimentación | 3V3 | VCC |
| Tierra | GND | GND |
| TX hacia radio | GPIO17 / UART1 TX | RXD0/RXD1 |
| RX desde radio | GPIO16 / UART1 RX | TXD0/TXD1 |
| Reset radio | GPIO27 | RESET_N / NRST |
| Botón seguridad | GPIO33 a GND | No aplica |
| LED estado | GPIO2 | No aplica |

**Regla de conexión UART:**

```text
TX ESP32 -> RX WS8856
RX ESP32 <- TX WS8856
```

Para el WS8856, si se usa UART0:

```text
DIO_7 = RXD0 del WS8856
DIO_8 = TXD0 del WS8856
```

## 10. Firmware embebido y dashboard

El firmware está implementado en ESP-IDF. Sus elementos principales son:

- `UART_PC`: interfaz serial entre dashboard y ESP32.
- `UART_RADIO`: puente serial hacia WS8856.
- Cola FreeRTOS `app_queue`: comunica eventos entre tareas.
- Tarea de lectura UART PC.
- Tarea de lectura UART radio.
- Tarea de temporización de 1 s.
- Tarea FSM principal.
- Servicio Wi-Fi para escaneo de APs y resumen por canal.
- Servicio BLE opcional, dependiente de configuración `sdkconfig`.
- GPIO de seguridad `TX_ARM` activo en bajo.
- GPIO `RESET_N` para reiniciar el módulo RF.

### Evidencia del dashboard

![Dashboard de control y resultados Wi-Fi](../03_anexos/fotos/dashboard_control.png){ width=95% }

La interfaz permite seleccionar puerto serial y baudrate, enviar comandos al firmware, consultar estado, ayuda y versión, y visualizar resultados del escaneo Wi-Fi 2.4 GHz con SSID, BSSID, canal, RSSI y autenticación.

## 11. Protocolo de comandos

| Comando | Función |
|---|---|
| `help` | Lista comandos disponibles. |
| `version` | Muestra versión de firmware. |
| `status` | Muestra estado, contadores y seguridad. |
| `radio_ping` | Envía `AT` al módulo RF. |
| `radio_status` | Envía `STATUS` al módulo RF. |
| `scan_start` | Entra a monitor periódico y envía `SCAN START`. |
| `scan_stop` | Detiene monitor y envía `SCAN STOP`. |
| `wifi_scan` | Escanea redes Wi-Fi 2.4 GHz. |
| `wifi_analyze` | Escanea y reporta todos los canales 1-14. |
| `wifi_channels` | Imprime resumen de canales cacheado. |
| `bt_scan` | Escanea anuncios BLE si Bluetooth está habilitado. |
| `reset_radio` | Pulso bajo en `RESET_N`. |
| `tx_test <payload>` | Prueba crítica de TX, requiere `TX_ARM`. |
| `stop` | Vuelve a estado base. |

## 12. Evidencia de validación

Evidencias observadas durante el desarrollo:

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

Interpretación:

- El dashboard envía comandos al ESP32.
- El ESP32 procesa comandos y cambia estados.
- El puente UART transmite hacia el WS8856.
- El botón `TX_ARM` activa correctamente la capa de seguridad.
- El reset del módulo RF se ejecuta por GPIO.
- El escaneo Wi-Fi 2.4 GHz ya produce resultados visibles en la interfaz.

Pendiente de cierre:

- Confirmar recepción desde WS8856 hacia ESP32 mediante `[RADIO_RX]`.
- Confirmar baudrate y UART activa del firmware de fábrica del WS8856.
- Confirmar set real de comandos del módulo.

## 13. Estado actual y limitaciones

El proyecto está en estado de prueba de concepto funcional para el controlador ESP32, dashboard serial y análisis Wi-Fi/BLE. La integración sub-GHz está parcialmente validada: el lado ESP32 -> WS8856 transmite comandos, pero aún se requiere confirmar el retorno WS8856 -> ESP32 y el protocolo real de comandos del módulo.

No se fabricó PCB final. La entrega se presenta como prototipo por módulos, con documentación de conexión, código, evidencia de pruebas y propuesta de siguiente versión. Para una versión PCB se debería integrar regulación de potencia, conectores, protecciones, puntos de prueba UART y separación física de la sección RF.

## 14. Mejoras para siguiente versión

- Confirmar manual de comandos del WS8856.
- Agregar autodetección de baudrate o configuración por menú.
- Separar físicamente alimentación RF y lógica digital.
- Implementar PCB con conectores etiquetados para UART0/UART1, RESET_N, GND y VCC.
- Agregar medición de corriente del módulo RF.
- Agregar almacenamiento de logs CSV/JSON desde el dashboard.
- Agregar pruebas con un segundo módulo sub-GHz autorizado.

## 15. Referencias técnicas

- Espressif ESP32-C3 Series Datasheet.
- Espressif ESP-IDF UART Driver Programming Guide.
- Texas Instruments CC1352P7 Datasheet.
- pySerial documentation.
- Documentación y fotografías generadas durante la prueba de concepto.
