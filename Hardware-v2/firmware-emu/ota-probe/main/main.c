// Emulation probe: partitions, otadata, OTA, bootloader rollback, network.
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_app_desc.h"
#include "esp_partition.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "esp_http_client.h"
#include "esp_https_ota.h"
#include "esp_psram.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#ifndef PROBE_VER
#define PROBE_VER "v1"
#endif
#define HOST "http://192.168.4.1:8000"
static const char *T = "PROBE";
static EventGroupHandle_t ev;

static void on_ip(void *a, esp_event_base_t b, int32_t id, void *d) {
    if (b == WIFI_EVENT && id == WIFI_EVENT_STA_START) esp_wifi_connect();
    else if (b == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) esp_wifi_connect();
    else if (b == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *e = d;
        ESP_LOGI(T, "NET-OK ip=" IPSTR, IP2STR(&e->ip_info.ip));
        xEventGroupSetBits(ev, 1);
    }
}

static void wifi_up(void) {
    ev = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t c = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&c));
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_ip, NULL);
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_ip, NULL);
    wifi_config_t w = {0};
    strcpy((char *)w.sta.ssid, "myssid");
    strcpy((char *)w.sta.password, "mypassword");
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &w));
    ESP_ERROR_CHECK(esp_wifi_start());
    xEventGroupWaitBits(ev, 1, pdFALSE, pdTRUE, portMAX_DELAY);
}

static void next_image(char *out, int len) {
    out[0] = 0;
    esp_http_client_config_t c = {.url = HOST "/next?from=" PROBE_VER};
    esp_http_client_handle_t h = esp_http_client_init(&c);
    if (esp_http_client_open(h, 0) == ESP_OK) {
        esp_http_client_fetch_headers(h);
        int n = esp_http_client_read(h, out, len - 1);
        out[n > 0 ? n : 0] = 0;
    }
    esp_http_client_cleanup(h);
}

static void list_partitions(void) {
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
    for (; it; it = esp_partition_next(it)) {
        const esp_partition_t *p = esp_partition_get(it);
        ESP_LOGI(T, "PART %-9s type=%d sub=0x%02x off=0x%06lx size=0x%06lx", p->label, p->type, p->subtype,
                 (unsigned long)p->address, (unsigned long)p->size);
    }
}

void app_main(void) {
    const esp_partition_t *run = esp_ota_get_running_partition();
    esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED;
    esp_ota_get_state_partition(run, &st);
    ESP_LOGI(T, "BOOT ver=%s app_desc=%s running=%s state=%d reset_reason=%d psram=%u",
             PROBE_VER, esp_app_get_description()->version, run->label, (int)st,
             (int)esp_reset_reason(), (unsigned)esp_psram_get_size());
    list_partitions();
    esp_err_t r = nvs_flash_init();
    if (r == ESP_ERR_NVS_NO_FREE_PAGES || r == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        r = nvs_flash_init();
    }
    ESP_LOGI(T, "NVS init=%s", esp_err_to_name(r));
    if (st == ESP_OTA_IMG_PENDING_VERIFY) {
        if (strncmp(PROBE_VER, "bad", 3) == 0) {
            ESP_LOGE(T, "BAD-IMAGE crashing before confirm");
            abort();
        }
        ESP_LOGI(T, "CONFIRM %s", esp_err_to_name(esp_ota_mark_app_valid_cancel_rollback()));
    }
    wifi_up();
    char nx[32];
    next_image(nx, sizeof nx);
    ESP_LOGI(T, "NEXT '%s'", nx);
    if (nx[0] && strcmp(nx, "none") != 0) {
        char url[96];
        snprintf(url, sizeof url, HOST "/%s.bin", nx);
        esp_http_client_config_t hc = {.url = url};
        esp_https_ota_config_t oc = {.http_config = &hc};
        const esp_partition_t *to = esp_ota_get_next_update_partition(NULL);
        ESP_LOGI(T, "OTA-START %s -> %s", url, to ? to->label : "?");
        r = esp_https_ota(&oc);
        ESP_LOGI(T, "OTA-END %s", esp_err_to_name(r));
        if (r == ESP_OK) esp_restart();
    }
    ESP_LOGI(T, "DONE ver=%s running=%s", PROBE_VER, run->label);
}
