#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/uart.h"
#if CONFIG_BT_ENABLED
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#endif
#include "esp_event.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define TAG "WS8856_CTRL"
#define FW_VERSION "0.4.0"

#if CONFIG_IDF_TARGET_ESP32
#define PIN_RADIO_UART_TX GPIO_NUM_17
#define PIN_RADIO_UART_RX GPIO_NUM_16
#define PIN_RADIO_RESET_N GPIO_NUM_27
#define PIN_TX_ARM GPIO_NUM_33
#define PIN_LED_STATUS GPIO_NUM_2
#else
#define PIN_RADIO_UART_TX GPIO_NUM_5
#define PIN_RADIO_UART_RX GPIO_NUM_4
#define PIN_RADIO_RESET_N GPIO_NUM_6
#define PIN_TX_ARM GPIO_NUM_3
#define PIN_LED_STATUS GPIO_NUM_10
#endif

#define UART_PC UART_NUM_0
#define UART_RADIO UART_NUM_1

#define UART_PC_BAUD 115200
#define UART_RADIO_BAUD 115200
#define UART_BUF_SIZE 512
#define LINE_BUF_SIZE 160
#define WIFI_SCAN_MAX_AP 32

typedef enum {
    STATE_INIT = 0,
    STATE_IDLE,
    STATE_RADIO_CONFIG,
    STATE_RADIO_MONITOR,
    STATE_TX_ARMED,
    STATE_TX_TEST_ACTIVE,
    STATE_ERROR
} app_state_t;

typedef enum {
    EV_PC_LINE = 0,
    EV_RADIO_LINE,
    EV_TX_ARM_PRESSED,
    EV_TX_ARM_RELEASED,
    EV_TIMER_TICK,
    EV_ERROR
} event_id_t;

typedef struct {
    event_id_t id;
    char line[LINE_BUF_SIZE];
} app_event_t;

static QueueHandle_t app_queue;
static volatile bool tx_arm_active;
static app_state_t app_state = STATE_INIT;
static uint32_t radio_rx_lines;
static uint32_t radio_tx_lines;
static uint32_t pc_rx_lines;
static uint32_t errors;
static bool wifi_ready;
static uint32_t wifi_scans;
static uint16_t last_wifi_total;
static uint16_t last_wifi_open;
static uint16_t last_wifi_weak;
static uint16_t last_wifi_hidden;
static uint16_t last_wifi_channel_count[15];
static int8_t last_wifi_channel_peak[15];
static bool last_wifi_valid;
#if CONFIG_BT_ENABLED
static bool bt_ready;
static volatile bool bt_scanning;
static uint32_t bt_scans;
static uint16_t bt_devices;
static int8_t bt_peak_rssi;
#endif

static const char *state_name(app_state_t state) {
    switch (state) {
        case STATE_INIT:
            return "INIT";
        case STATE_IDLE:
            return "IDLE";
        case STATE_RADIO_CONFIG:
            return "RADIO_CONFIG";
        case STATE_RADIO_MONITOR:
            return "RADIO_MONITOR";
        case STATE_TX_ARMED:
            return "TX_ARMED";
        case STATE_TX_TEST_ACTIVE:
            return "TX_TEST_ACTIVE";
        case STATE_ERROR:
            return "ERROR";
        default:
            return "UNKNOWN";
    }
}

static uint32_t uptime_s(void) {
    return (uint32_t)(esp_timer_get_time() / 1000000ULL);
}

static void pc_write(const char *text) {
    uart_write_bytes(UART_PC, text, strlen(text));
}

static void pc_printf(const char *fmt, ...) {
    char buf[256];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    pc_write(buf);
}

static void publish_state(const char *reason) {
    pc_printf("[STATE] state=%s tx_arm=%s monitor=%s uptime=%lu version=%s reason=%s\r\n",
              state_name(app_state),
              tx_arm_active ? "ACTIVE" : "inactive",
              app_state == STATE_RADIO_MONITOR ? "on" : "off",
              (unsigned long)uptime_s(),
              FW_VERSION,
              reason ? reason : "update");
}

static void publish_status(void) {
    pc_printf("[STATUS] state=%s tx_arm=%s uptime=%lu radio_tx=%lu radio_rx=%lu pc_rx=%lu errors=%lu wifi=%s wifi_scans=%lu bt=%s\r\n",
              state_name(app_state),
              tx_arm_active ? "ACTIVE" : "inactive",
              (unsigned long)uptime_s(),
              (unsigned long)radio_tx_lines,
              (unsigned long)radio_rx_lines,
              (unsigned long)pc_rx_lines,
              (unsigned long)errors,
              wifi_ready ? "ready" : "off",
              (unsigned long)wifi_scans,
#if CONFIG_BT_ENABLED
              bt_ready ? "ready" : "off"
#else
              "unavailable"
#endif
    );
}

static const char *wifi_auth_name(wifi_auth_mode_t auth) {
    switch (auth) {
        case WIFI_AUTH_OPEN:
            return "OPEN";
        case WIFI_AUTH_WEP:
            return "WEP";
        case WIFI_AUTH_WPA_PSK:
            return "WPA";
        case WIFI_AUTH_WPA2_PSK:
            return "WPA2";
        case WIFI_AUTH_WPA_WPA2_PSK:
            return "WPA/WPA2";
        case WIFI_AUTH_WPA2_ENTERPRISE:
            return "WPA2_ENT";
        case WIFI_AUTH_WPA3_PSK:
            return "WPA3";
        case WIFI_AUTH_WPA2_WPA3_PSK:
            return "WPA2/WPA3";
        default:
            return "UNKNOWN";
    }
}

static void sanitize_ssid(const uint8_t *src, char *dst, size_t dst_len) {
    size_t out = 0;
    for (size_t i = 0; src[i] != 0 && out + 1 < dst_len; i++) {
        const char ch = (char)src[i];
        dst[out++] = (ch >= 32 && ch <= 126 && ch != '"') ? ch : '_';
    }
    dst[out] = '\0';
}

static void init_wifi_scan(void) {
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);
    ESP_ERROR_CHECK(esp_netif_init());
    err = esp_event_loop_create_default();
    if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
        ESP_ERROR_CHECK(err);
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
    wifi_ready = true;
}

static void wifi_scan_report(bool verbose) {
    if (!wifi_ready) {
        pc_write("[WIFI_ERR] scanner not ready\r\n");
        return;
    }

    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = true,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time.active.min = 80,
        .scan_time.active.max = 180,
    };

    pc_write("[WIFI_SCAN] start band=2.4GHz mode=wifi-ap\r\n");
    esp_err_t err = esp_wifi_scan_start(&scan_config, true);
    if (err != ESP_OK) {
        errors++;
        pc_printf("[WIFI_ERR] scan_start err=%s\r\n", esp_err_to_name(err));
        return;
    }

    uint16_t ap_count = 0;
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_num(&ap_count));
    wifi_ap_record_t aps[WIFI_SCAN_MAX_AP] = {0};
    uint16_t returned = ap_count < WIFI_SCAN_MAX_AP ? ap_count : WIFI_SCAN_MAX_AP;
    ESP_ERROR_CHECK(esp_wifi_scan_get_ap_records(&returned, aps));

    uint16_t channel_count[15] = {0};
    int8_t channel_peak[15];
    uint16_t open_count = 0;
    uint16_t weak_count = 0;
    uint16_t hidden_count = 0;
    for (size_t i = 0; i < 15; i++) {
        channel_peak[i] = -127;
    }

    for (uint16_t i = 0; i < returned; i++) {
        if (aps[i].authmode == WIFI_AUTH_OPEN) {
            open_count++;
        }
        if (aps[i].authmode == WIFI_AUTH_WEP || aps[i].authmode == WIFI_AUTH_WPA_PSK) {
            weak_count++;
        }
        if (aps[i].ssid[0] == 0) {
            hidden_count++;
        }
        const uint8_t channel = aps[i].primary;
        if (channel > 0 && channel < 15) {
            channel_count[channel]++;
            if (aps[i].rssi > channel_peak[channel]) {
                channel_peak[channel] = aps[i].rssi;
            }
        }
    }
    memcpy(last_wifi_channel_count, channel_count, sizeof(channel_count));
    memcpy(last_wifi_channel_peak, channel_peak, sizeof(channel_peak));
    last_wifi_total = ap_count;
    last_wifi_open = open_count;
    last_wifi_weak = weak_count;
    last_wifi_hidden = hidden_count;
    last_wifi_valid = true;

    wifi_scans++;
    pc_printf("[WIFI_SUMMARY] total=%u shown=%u open=%u weak=%u hidden=%u scan=%lu\r\n",
              ap_count,
              returned,
              open_count,
              weak_count,
              hidden_count,
              (unsigned long)wifi_scans);

    for (uint8_t ch = 1; ch < 15; ch++) {
        if (channel_count[ch] > 0 || verbose) {
            pc_printf("[WIFI_CH] ch=%u aps=%u peak_rssi=%d\r\n",
                      ch,
                      channel_count[ch],
                      channel_count[ch] > 0 ? channel_peak[ch] : -127);
        }
    }

    for (uint16_t i = 0; i < returned; i++) {
        char ssid[33];
        sanitize_ssid(aps[i].ssid, ssid, sizeof(ssid));
        pc_printf("[WIFI_AP] ssid=\"%s\" bssid=%02x:%02x:%02x:%02x:%02x:%02x ch=%u rssi=%d auth=%s\r\n",
                  ssid[0] ? ssid : "<hidden>",
                  aps[i].bssid[0],
                  aps[i].bssid[1],
                  aps[i].bssid[2],
                  aps[i].bssid[3],
                  aps[i].bssid[4],
                  aps[i].bssid[5],
                  aps[i].primary,
                  aps[i].rssi,
                  wifi_auth_name(aps[i].authmode));
    }

    pc_write("[WIFI_SCAN] done\r\n");
}

static void wifi_channel_report(void) {
    if (!last_wifi_valid) {
        wifi_scan_report(true);
        return;
    }
    pc_printf("[WIFI_SUMMARY] total=%u open=%u weak=%u hidden=%u cached=1\r\n",
              last_wifi_total,
              last_wifi_open,
              last_wifi_weak,
              last_wifi_hidden);
    for (uint8_t ch = 1; ch < 15; ch++) {
        pc_printf("[WIFI_CH] ch=%u aps=%u peak_rssi=%d\r\n",
                  ch,
                  last_wifi_channel_count[ch],
                  last_wifi_channel_count[ch] > 0 ? last_wifi_channel_peak[ch] : -127);
    }
}

static void radio_diag_report(void) {
    const uint32_t total = radio_tx_lines + radio_rx_lines;
    const uint32_t rx_ratio = total > 0 ? (radio_rx_lines * 100U) / total : 0;
    pc_printf("[RADIO_DIAG] tx=%lu rx=%lu rx_ratio=%lu errors=%lu uart=UART1 tx_gpio=%d rx_gpio=%d reset_gpio=%d baud=%d\r\n",
              (unsigned long)radio_tx_lines,
              (unsigned long)radio_rx_lines,
              (unsigned long)rx_ratio,
              (unsigned long)errors,
              PIN_RADIO_UART_TX,
              PIN_RADIO_UART_RX,
              PIN_RADIO_RESET_N,
              UART_RADIO_BAUD);
    if (radio_tx_lines > 0 && radio_rx_lines == 0) {
        pc_write("[RADIO_HINT] No RADIO_RX seen: check TX/RX crossing, GND, WS8856 UART0/UART1, baudrate and command set\r\n");
    } else if (radio_rx_lines > 0) {
        pc_write("[RADIO_HINT] RADIO_RX has been observed; inspect command mapping if responses are not meaningful\r\n");
    } else {
        pc_write("[RADIO_HINT] Send radio_ping or radio_status to exercise the WS8856 UART link\r\n");
    }
}

static void security_audit_report(void) {
    pc_write("[AUDIT] start scope=local_inventory mode=defensive\r\n");
    publish_status();
    radio_diag_report();
    if (!last_wifi_valid) {
        wifi_scan_report(false);
    }
    pc_printf("[AUDIT_FINDING] area=wifi severity=%s open_networks=%u note=\"Open Wi-Fi networks expose traffic metadata and should be avoided for sensitive work\"\r\n",
              last_wifi_open > 0 ? "medium" : "info",
              last_wifi_open);
    pc_printf("[AUDIT_FINDING] area=wifi severity=%s weak_networks=%u note=\"WEP/WPA networks should be upgraded to WPA2/WPA3\"\r\n",
              last_wifi_weak > 0 ? "high" : "info",
              last_wifi_weak);
    pc_printf("[AUDIT_FINDING] area=wifi severity=%s hidden_networks=%u note=\"Hidden SSIDs do not provide real security\"\r\n",
              last_wifi_hidden > 0 ? "low" : "info",
              last_wifi_hidden);
    pc_printf("[AUDIT_FINDING] area=radio severity=%s tx=%lu rx=%lu note=\"WS8856 UART should show RADIO_RX after valid commands\"\r\n",
              (radio_tx_lines > 0 && radio_rx_lines == 0) ? "medium" : "info",
              (unsigned long)radio_tx_lines,
              (unsigned long)radio_rx_lines);
    pc_printf("[AUDIT_FINDING] area=safety severity=%s tx_arm=%s note=\"TX tests are blocked unless TX_ARM is active\"\r\n",
              tx_arm_active ? "medium" : "info",
              tx_arm_active ? "active" : "inactive");
#if CONFIG_BT_ENABLED
    pc_printf("[AUDIT_FINDING] area=bluetooth severity=info devices_seen=%u note=\"BLE scan is passive inventory from advertisements\"\r\n",
              bt_devices);
#else
    pc_write("[AUDIT_FINDING] area=bluetooth severity=info note=\"Bluetooth scan is not enabled in sdkconfig\"\r\n");
#endif
    pc_write("[AUDIT] done\r\n");
}

#if CONFIG_BT_ENABLED
static const char *ble_addr_type_name(esp_ble_addr_type_t type) {
    switch (type) {
        case BLE_ADDR_TYPE_PUBLIC:
            return "public";
        case BLE_ADDR_TYPE_RANDOM:
            return "random";
        case BLE_ADDR_TYPE_RPA_PUBLIC:
            return "rpa_public";
        case BLE_ADDR_TYPE_RPA_RANDOM:
            return "rpa_random";
        default:
            return "unknown";
    }
}

static void ble_gap_cb(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
    if (event == ESP_GAP_BLE_SCAN_PARAM_SET_COMPLETE_EVT) {
        return;
    }
    if (event != ESP_GAP_BLE_SCAN_RESULT_EVT) {
        return;
    }
    esp_ble_gap_cb_param_t *scan = param;
    if (scan->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT) {
        uint8_t name_len = 0;
        uint8_t *name = esp_ble_resolve_adv_data(scan->scan_rst.ble_adv,
                                                 ESP_BLE_AD_TYPE_NAME_CMPL,
                                                 &name_len);
        char name_buf[33] = {0};
        if (name && name_len > 0) {
            const uint8_t copy_len = name_len < sizeof(name_buf) - 1 ? name_len : sizeof(name_buf) - 1;
            for (uint8_t i = 0; i < copy_len; i++) {
                const char ch = (char)name[i];
                name_buf[i] = (ch >= 32 && ch <= 126 && ch != '"') ? ch : '_';
            }
        } else {
            strlcpy(name_buf, "<unknown>", sizeof(name_buf));
        }
        bt_devices++;
        if (scan->scan_rst.rssi > bt_peak_rssi) {
            bt_peak_rssi = scan->scan_rst.rssi;
        }
        pc_printf("[BT_DEV] name=\"%s\" addr=%02x:%02x:%02x:%02x:%02x:%02x type=%s rssi=%d adv_len=%u\r\n",
                  name_buf,
                  scan->scan_rst.bda[0],
                  scan->scan_rst.bda[1],
                  scan->scan_rst.bda[2],
                  scan->scan_rst.bda[3],
                  scan->scan_rst.bda[4],
                  scan->scan_rst.bda[5],
                  ble_addr_type_name(scan->scan_rst.ble_addr_type),
                  scan->scan_rst.rssi,
                  scan->scan_rst.adv_data_len);
    } else if (scan->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_CMPL_EVT) {
        bt_scanning = false;
        bt_scans++;
        pc_printf("[BT_SUMMARY] devices=%u peak_rssi=%d scan=%lu\r\n",
                  bt_devices,
                  bt_devices > 0 ? bt_peak_rssi : -127,
                  (unsigned long)bt_scans);
        pc_write("[BT_SCAN] done\r\n");
    }
}

static void init_bt_scan(void) {
    esp_err_t ret = esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "classic bt mem release: %s", esp_err_to_name(ret));
    }
    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ret = esp_bt_controller_init(&bt_cfg);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "bt controller init: %s", esp_err_to_name(ret));
        return;
    }
    ret = esp_bt_controller_enable(ESP_BT_MODE_BLE);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "bt controller enable: %s", esp_err_to_name(ret));
        return;
    }
    ret = esp_bluedroid_init();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "bluedroid init: %s", esp_err_to_name(ret));
        return;
    }
    ret = esp_bluedroid_enable();
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGW(TAG, "bluedroid enable: %s", esp_err_to_name(ret));
        return;
    }
    ESP_ERROR_CHECK(esp_ble_gap_register_callback(ble_gap_cb));
    bt_ready = true;
}

static void bt_scan_report(void) {
    if (!bt_ready) {
        pc_write("[BT_ERR] scanner not ready or Bluetooth disabled\r\n");
        return;
    }
    if (bt_scanning) {
        pc_write("[BT_ERR] scan already running\r\n");
        return;
    }
    bt_devices = 0;
    bt_peak_rssi = -127;
    bt_scanning = true;
    esp_ble_scan_params_t scan_params = {
        .scan_type = BLE_SCAN_TYPE_ACTIVE,
        .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
        .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
        .scan_interval = 0x80,
        .scan_window = 0x40,
        .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE,
    };
    pc_write("[BT_SCAN] start mode=ble duration=6s\r\n");
    esp_err_t ret = esp_ble_gap_set_scan_params(&scan_params);
    if (ret != ESP_OK) {
        bt_scanning = false;
        pc_printf("[BT_ERR] set_scan_params err=%s\r\n", esp_err_to_name(ret));
        return;
    }
    ret = esp_ble_gap_start_scanning(6);
    if (ret != ESP_OK) {
        bt_scanning = false;
        pc_printf("[BT_ERR] start_scanning err=%s\r\n", esp_err_to_name(ret));
    }
}
#else
static void init_bt_scan(void) {
}

static void bt_scan_report(void) {
    pc_write("[BT_ERR] Bluetooth disabled in sdkconfig. Enable CONFIG_BT_ENABLED and CONFIG_BT_BLUEDROID_ENABLED.\r\n");
}
#endif

static void radio_write_line(const char *line) {
    uart_write_bytes(UART_RADIO, line, strlen(line));
    uart_write_bytes(UART_RADIO, "\r\n", 2);
    radio_tx_lines++;
    pc_printf("[RADIO_TX] %s\r\n", line);
}

static void radio_cmd_ping(void) {
    radio_write_line("AT");
}

static void radio_cmd_status(void) {
    radio_write_line("STATUS");
}

static void radio_cmd_scan_start(void) {
    radio_write_line("SCAN START");
}

static void radio_cmd_scan_stop(void) {
    radio_write_line("SCAN STOP");
}

static void radio_cmd_tx_test(const char *payload) {
    char cmd[LINE_BUF_SIZE];
    snprintf(cmd, sizeof(cmd), "TX TEST %s", payload && payload[0] ? payload : "hello");
    radio_write_line(cmd);
}

static void radio_reset_pulse(void) {
    pc_write("[INFO] Resetting WS8856\r\n");
    gpio_set_level(PIN_RADIO_RESET_N, 0);
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(PIN_RADIO_RESET_N, 1);
    vTaskDelay(pdMS_TO_TICKS(300));
}

static void IRAM_ATTR tx_arm_isr(void *arg) {
    (void)arg;
    const int level = gpio_get_level(PIN_TX_ARM);
    app_event_t ev = {0};
    ev.id = level == 0 ? EV_TX_ARM_PRESSED : EV_TX_ARM_RELEASED;
    BaseType_t higher_priority_task_woken = pdFALSE;
    xQueueSendFromISR(app_queue, &ev, &higher_priority_task_woken);
    if (higher_priority_task_woken) {
        portYIELD_FROM_ISR();
    }
}

static void init_gpio(void) {
    const gpio_config_t out_conf = {
        .pin_bit_mask = (1ULL << PIN_LED_STATUS) | (1ULL << PIN_RADIO_RESET_N),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&out_conf));
    gpio_set_level(PIN_LED_STATUS, 0);
    gpio_set_level(PIN_RADIO_RESET_N, 1);

    const gpio_config_t in_conf = {
        .pin_bit_mask = (1ULL << PIN_TX_ARM),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&in_conf));
    tx_arm_active = gpio_get_level(PIN_TX_ARM) == 0;

    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(PIN_TX_ARM, tx_arm_isr, NULL));
}

static void init_uart(uart_port_t port, int baud) {
    const uart_config_t cfg = {
        .baud_rate = baud,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(port, UART_BUF_SIZE, UART_BUF_SIZE, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(port, &cfg));
}

static void init_uart_radio(void) {
    init_uart(UART_RADIO, UART_RADIO_BAUD);
    ESP_ERROR_CHECK(uart_set_pin(UART_RADIO, PIN_RADIO_UART_TX, PIN_RADIO_UART_RX,
                                 UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

static void uart_line_task(void *arg) {
    const uart_port_t port = (uart_port_t)(intptr_t)arg;
    char line[LINE_BUF_SIZE] = {0};
    size_t idx = 0;
    uint8_t ch = 0;

    while (true) {
        const int n = uart_read_bytes(port, &ch, 1, pdMS_TO_TICKS(100));
        if (n <= 0) {
            continue;
        }

        if (ch == '\r') {
            continue;
        }

        if (ch == '\n') {
            line[idx] = '\0';
            if (idx > 0) {
                app_event_t ev = {0};
                ev.id = port == UART_PC ? EV_PC_LINE : EV_RADIO_LINE;
                strlcpy(ev.line, line, sizeof(ev.line));
                xQueueSend(app_queue, &ev, pdMS_TO_TICKS(10));
            }
            idx = 0;
            memset(line, 0, sizeof(line));
            continue;
        }

        if (idx < sizeof(line) - 1) {
            line[idx++] = (char)ch;
        } else {
            idx = 0;
            memset(line, 0, sizeof(line));
            errors++;
            pc_write("[ERR] input line too long\r\n");
        }
    }
}

static void tick_task(void *arg) {
    (void)arg;
    while (true) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        app_event_t ev = {.id = EV_TIMER_TICK};
        xQueueSend(app_queue, &ev, pdMS_TO_TICKS(10));
    }
}

static void print_help(void) {
    pc_write(
        "\r\nCommands:\r\n"
        "  help                 Show commands\r\n"
        "  version              Show firmware version\r\n"
        "  status               Show controller status\r\n"
        "  radio_ping           Send ping/test command to WS8856\r\n"
        "  radio_status         Ask WS8856 status\r\n"
        "  radio_diag           Diagnose WS8856 UART link\r\n"
        "  scan_start           Start periodic radio monitor\r\n"
        "  scan_stop            Stop periodic radio monitor\r\n"
        "  wifi_scan            Scan Wi-Fi 2.4 GHz APs\r\n"
        "  wifi_analyze         Scan APs and print all channel rows\r\n"
        "  wifi_channels        Print cached channel utilization\r\n"
        "  bt_scan              Scan Bluetooth Low Energy advertisements\r\n"
        "  security_audit       Defensive local security audit\r\n"
        "  reset_radio          Pulse WS8856 RESET_N\r\n"
        "  tx_test <payload>    Critical TX test, requires TX_ARM\r\n"
        "  stop                 Return to IDLE\r\n\r\n");
}

static void handle_pc_command(char *line) {
    pc_rx_lines++;
    pc_printf("[PC_CMD] %s\r\n", line);

    if (strcmp(line, "help") == 0) {
        print_help();
    } else if (strcmp(line, "version") == 0) {
        pc_printf("[VERSION] %s\r\n", FW_VERSION);
    } else if (strcmp(line, "status") == 0) {
        publish_status();
    } else if (strcmp(line, "radio_ping") == 0) {
        radio_cmd_ping();
    } else if (strcmp(line, "radio_status") == 0) {
        radio_cmd_status();
    } else if (strcmp(line, "radio_diag") == 0) {
        radio_diag_report();
    } else if (strcmp(line, "scan_start") == 0) {
        app_state = STATE_RADIO_MONITOR;
        radio_cmd_scan_start();
        pc_write("[OK] scan monitor started\r\n");
        publish_state("scan_start");
    } else if (strcmp(line, "scan_stop") == 0) {
        radio_cmd_scan_stop();
        app_state = tx_arm_active ? STATE_TX_ARMED : STATE_IDLE;
        pc_write("[OK] scan monitor stopped\r\n");
        publish_state("scan_stop");
    } else if (strcmp(line, "wifi_scan") == 0) {
        wifi_scan_report(false);
    } else if (strcmp(line, "wifi_analyze") == 0) {
        wifi_scan_report(true);
    } else if (strcmp(line, "wifi_channels") == 0) {
        wifi_channel_report();
    } else if (strcmp(line, "bt_scan") == 0) {
        bt_scan_report();
    } else if (strcmp(line, "security_audit") == 0) {
        security_audit_report();
    } else if (strcmp(line, "reset_radio") == 0) {
        app_state = STATE_RADIO_CONFIG;
        publish_state("reset_radio");
        radio_reset_pulse();
        app_state = tx_arm_active ? STATE_TX_ARMED : STATE_IDLE;
        pc_write("[OK] radio reset done\r\n");
        publish_state("reset_done");
    } else if (strncmp(line, "tx_test", 7) == 0) {
        const char *payload = line + 7;
        while (*payload == ' ') {
            payload++;
        }
        if (!tx_arm_active) {
            errors++;
            pc_write("[ERR] tx_test rejected: TX_ARM inactive\r\n");
            publish_status();
            return;
        }
        app_state = STATE_TX_TEST_ACTIVE;
        publish_state("tx_test");
        radio_cmd_tx_test(payload);
        app_state = STATE_TX_ARMED;
        publish_state("tx_test_sent");
    } else if (strcmp(line, "stop") == 0) {
        app_state = tx_arm_active ? STATE_TX_ARMED : STATE_IDLE;
        pc_write("[OK] stop accepted\r\n");
        publish_state("stop");
    } else {
        errors++;
        pc_write("[ERR] Unknown command. Type help.\r\n");
    }
}

static void app_fsm_task(void *arg) {
    (void)arg;
    app_event_t ev;
    app_state = tx_arm_active ? STATE_TX_ARMED : STATE_IDLE;

    pc_printf("\r\n[BOOT] ESP32/ESP32-C3 WS8856 controller version=%s\r\n", FW_VERSION);
    pc_write("[INFO] Type help for command list\r\n");
    publish_state("boot");

    while (true) {
        if (xQueueReceive(app_queue, &ev, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        switch (ev.id) {
            case EV_PC_LINE:
                handle_pc_command(ev.line);
                break;

            case EV_RADIO_LINE:
                radio_rx_lines++;
                pc_printf("[RADIO_RX] %s\r\n", ev.line);
                break;

            case EV_TX_ARM_PRESSED:
                tx_arm_active = true;
                if (app_state != STATE_RADIO_MONITOR && app_state != STATE_TX_TEST_ACTIVE) {
                    app_state = STATE_TX_ARMED;
                }
                pc_write("[SAFETY] TX_ARM active\r\n");
                publish_state("tx_arm");
                break;

            case EV_TX_ARM_RELEASED:
                tx_arm_active = false;
                if (app_state == STATE_TX_ARMED || app_state == STATE_TX_TEST_ACTIVE) {
                    app_state = STATE_IDLE;
                }
                pc_write("[SAFETY] TX_ARM released\r\n");
                publish_state("tx_disarm");
                break;

            case EV_TIMER_TICK:
                gpio_set_level(PIN_LED_STATUS, app_state == STATE_IDLE ? 0 : !gpio_get_level(PIN_LED_STATUS));
                if (app_state == STATE_RADIO_MONITOR) {
                    radio_cmd_status();
                }
                break;

            case EV_ERROR:
            default:
                errors++;
                app_state = STATE_ERROR;
                pc_write("[ERR] internal error\r\n");
                publish_state("error");
                break;
        }
    }
}

void app_main(void) {
    app_queue = xQueueCreate(24, sizeof(app_event_t));
    if (!app_queue) {
        ESP_LOGE(TAG, "Failed to create queue");
        return;
    }

    init_gpio();
    init_uart(UART_PC, UART_PC_BAUD);
    init_uart_radio();
    init_wifi_scan();
    init_bt_scan();

    xTaskCreate(uart_line_task, "uart_pc_task", 4096, (void *)UART_PC, 10, NULL);
    xTaskCreate(uart_line_task, "uart_radio_task", 4096, (void *)UART_RADIO, 10, NULL);
    xTaskCreate(tick_task, "tick_task", 2048, NULL, 5, NULL);
    xTaskCreate(app_fsm_task, "app_fsm_task", 4096, NULL, 8, NULL);
}
