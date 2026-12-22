// ESP32 side of the sensor node.
// Receives 18-byte packets from the STM32 over SPI (ESP32 is the slave),
// checks them, and serves a little web dashboard over WiFi.
// Each packet has the STM32's chip temperature, the raw ADC value, and how many
// times the Nucleo's button has been pressed.
//
// Pins (ESP32-C3 RUST board):
//   SCK GPIO4, MOSI GPIO5, MISO GPIO6, CS GPIO1, READY GPIO3 (output to STM32)

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "nvs_flash.h"
#include "secrets.h"     // WIFI_SSID and WIFI_PASS (not on GitHub)

#define PIN_SCK   4
#define PIN_MOSI  5
#define PIN_MISO  6
#define PIN_CS    1
#define PIN_READY 3

#define HISTORY 60   // last 6 seconds at 10 Hz

static const char *TAG = "node";

// latest data, shared between the SPI task and the web server
static SemaphoreHandle_t lock;
static int16_t temp;
static uint16_t adc_raw;
static uint32_t presses, time_ms;
static int good = 0, bad = 0, dropped = 0;
static int16_t temp_hist[HISTORY];
static int hist_pos = 0;

// ---------- SPI ----------

// READY goes high when a receive is queued and low once it's done,
// so the STM32 only sends when we can actually take it
static void IRAM_ATTR ready_high(spi_slave_transaction_t *t) { gpio_set_level(PIN_READY, 1); }
static void IRAM_ATTR ready_low(spi_slave_transaction_t *t)  { gpio_set_level(PIN_READY, 0); }

static uint8_t crc8(const uint8_t *data, int len)
{
    uint8_t crc = 0;
    for (int i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc & 0x80) ? (crc << 1) ^ 0x07 : crc << 1;
    }
    return crc;
}

static void spi_task(void *arg)
{
    WORD_ALIGNED_ATTR static uint8_t rx[20];   // DMA wants a multiple of 4
    WORD_ALIGNED_ATTR static uint8_t tx[20] = {0};
    spi_slave_transaction_t t;
    int last_seq = -1;

    while (1) {
        memset(rx, 0, sizeof(rx));
        memset(&t, 0, sizeof(t));
        t.length = sizeof(rx) * 8;
        t.rx_buffer = rx;
        t.tx_buffer = tx;
        spi_slave_transmit(SPI2_HOST, &t, portMAX_DELAY);

        if (t.trans_len < 18 * 8 || rx[0] != 0xAA || rx[1] != 0x55 || rx[4] != 12
            || crc8(&rx[2], 15) != rx[17]) {
            bad++;
            continue;
        }

        uint8_t seq = rx[3];
        if (last_seq >= 0 && seq != (uint8_t)(last_seq + 1))
            dropped += (uint8_t)(seq - last_seq - 1);
        last_seq = seq;

        xSemaphoreTake(lock, portMAX_DELAY);
        time_ms = rx[5] | (rx[6] << 8) | (rx[7] << 16) | ((uint32_t)rx[8] << 24);
        temp = rx[9] | (rx[10] << 8);
        adc_raw = rx[11] | (rx[12] << 8);
        presses = rx[13] | (rx[14] << 8) | (rx[15] << 16) | ((uint32_t)rx[16] << 24);
        temp_hist[hist_pos] = temp;
        hist_pos = (hist_pos + 1) % HISTORY;
        good++;
        xSemaphoreGive(lock);
    }
}

static void spi_setup(void)
{
    gpio_reset_pin(PIN_READY);
    gpio_set_direction(PIN_READY, GPIO_MODE_OUTPUT);
    gpio_set_level(PIN_READY, 0);
    gpio_set_pull_mode(PIN_CS, GPIO_PULLUP_ONLY);   // CS idles high

    spi_bus_config_t bus = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
    };
    spi_slave_interface_config_t slave = {
        .mode = 0,
        .spics_io_num = PIN_CS,
        .queue_size = 2,
        .post_setup_cb = ready_high,
        .post_trans_cb = ready_low,
    };
    ESP_ERROR_CHECK(spi_slave_initialize(SPI2_HOST, &bus, &slave, SPI_DMA_CH_AUTO));
}

// ---------- WiFi ----------

static void wifi_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
        esp_wifi_connect();
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = (ip_event_got_ip_t *)data;
        ESP_LOGI(TAG, "dashboard at http://" IPSTR, IP2STR(&e->ip_info.ip));
    }
}

static void wifi_setup(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, wifi_event, NULL);

    wifi_config_t wc = {0};
    strncpy((char *)wc.sta.ssid, WIFI_SSID, sizeof(wc.sta.ssid));
    strncpy((char *)wc.sta.password, WIFI_PASS, sizeof(wc.sta.password));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wc));
    ESP_ERROR_CHECK(esp_wifi_start());
}

// ---------- web server ----------

static const char *PAGE =
    "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width'>"
    "<title>Sensor node</title>"
    "<style>body{font-family:sans-serif;margin:20px}b{font-size:1.6em}</style></head><body>"
    "<h2>Sensor node</h2>"
    "<p>STM32 chip temperature: <b id=t>-</b> C</p>"
    "<p>Button presses: <b id=b>-</b></p>"
    "<p>Raw ADC: <b id=r>-</b></p>"
    "<canvas id=c width=300 height=80 style='border:1px solid #ccc'></canvas>"
    "<p id=s></p>"
    "<script>"
    "async function update(){"
    " let d=await (await fetch('/data')).json();"
    " t.textContent=(d.temp/100).toFixed(2);"
    " b.textContent=d.presses;"
    " r.textContent=d.raw;"
    " s.textContent='good '+d.good+' | bad crc '+d.bad+' | dropped '+d.dropped;"
    " let g=c.getContext('2d'),a=d.hist,lo=Math.min(...a),hi=Math.max(...a);"
    " if(hi-lo<200){let m=(hi+lo)/2;lo=m-100;hi=m+100;}"
    " g.clearRect(0,0,300,80);g.beginPath();"
    " a.forEach((v,i)=>g.lineTo(i*300/(a.length-1),75-70*(v-lo)/(hi-lo)));g.stroke();"
    "}"
    "setInterval(update,500);update();"
    "</script></body></html>";

static esp_err_t page_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, PAGE, HTTPD_RESP_USE_STRLEN);
}

static esp_err_t data_handler(httpd_req_t *req)
{
    char buf[800];
    int n;

    xSemaphoreTake(lock, portMAX_DELAY);
    n = snprintf(buf, sizeof(buf),
                 "{\"temp\":%d,\"raw\":%u,\"presses\":%lu,\"time\":%lu,"
                 "\"good\":%d,\"bad\":%d,\"dropped\":%d,\"hist\":[",
                 temp, adc_raw, (unsigned long)presses, (unsigned long)time_ms, good, bad, dropped);
    for (int i = 0; i < HISTORY; i++) {
        int idx = (hist_pos + i) % HISTORY;   // oldest first
        n += snprintf(buf + n, sizeof(buf) - n, "%s%d", i ? "," : "", temp_hist[idx]);
    }
    xSemaphoreGive(lock);
    snprintf(buf + n, sizeof(buf) - n, "]}");

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, buf, HTTPD_RESP_USE_STRLEN);
}

static void server_setup(void)
{
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    httpd_uri_t page = { .uri = "/", .method = HTTP_GET, .handler = page_handler };
    httpd_uri_t data = { .uri = "/data", .method = HTTP_GET, .handler = data_handler };
    httpd_register_uri_handler(server, &page);
    httpd_register_uri_handler(server, &data);
}

void app_main(void)
{
    esp_err_t err = nvs_flash_init();   // WiFi needs NVS
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }

    lock = xSemaphoreCreateMutex();
    spi_setup();
    xTaskCreate(spi_task, "spi", 4096, NULL, 5, NULL);
    wifi_setup();
    server_setup();
    ESP_LOGI(TAG, "started, waiting for packets");
}
