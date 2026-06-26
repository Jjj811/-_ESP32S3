#include "wifi.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define TAG "WIFI"
#define WIFI_CONNECTED_BIT BIT0
#define NVS_NAMESPACE "wifi"
#define NVS_KEY_SSID "ssid"
#define NVS_KEY_PASS "pass"

static EventGroupHandle_t wifi_event;
static bool connected = false;

static void event_handler(void* arg, esp_event_base_t base, int32_t id, void* data)
{
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        connected = false;
        esp_wifi_connect();
    }
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        connected = true;
        xEventGroupSetBits(wifi_event, WIFI_CONNECTED_BIT);
    }
}

static void wifi_save(const char* ssid, const char* pass)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h) == ESP_OK) {
        nvs_set_str(h, NVS_KEY_SSID, ssid);
        nvs_set_str(h, NVS_KEY_PASS, pass);
        nvs_commit(h);
        nvs_close(h);
    }
}

static bool wifi_load(char* ssid, char* pass, size_t len)
{
    nvs_handle_t h;
    if (nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) return false;
    bool ok = (nvs_get_str(h, NVS_KEY_SSID, ssid, &len) == ESP_OK &&
               nvs_get_str(h, NVS_KEY_PASS, pass, &len) == ESP_OK);
    nvs_close(h);
    return ok;
}

void wifi_init_sta(void)
{
    nvs_flash_init();
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();
    wifi_event = xEventGroupCreate();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event_handler, NULL, NULL);
    esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event_handler, NULL, NULL);

    char ssid[32] = {0}, pass[64] = {0};
    bool has_hist = wifi_load(ssid, pass, sizeof(ssid));

    wifi_config_t wcfg = {0};
    if (has_hist) {
        strncpy((char*)wcfg.sta.ssid, ssid, 31);
        strncpy((char*)wcfg.sta.password, pass, 63);
    } else {
        strcpy((char*)wcfg.sta.ssid, "Jjj");
        strcpy((char*)wcfg.sta.password, "55555555");
    }

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wcfg);
    esp_wifi_start();
    xEventGroupWaitBits(wifi_event, WIFI_CONNECTED_BIT, pdFALSE, pdFALSE, portMAX_DELAY);

    if (!has_hist) wifi_save((char*)wcfg.sta.ssid, (char*)wcfg.sta.password);
    ESP_LOGI(TAG, "WiFi connected");
}

bool wifi_is_connected(void) { return connected; }