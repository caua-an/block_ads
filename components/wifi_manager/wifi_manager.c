#include <string.h>

#include "wifi_manager.h"
#include "sdkconfig.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#define WIFI_CONNECTED_BIT BIT0

static const char *TAG = "WIFI_MANAGER";
static EventGroupHandle_t wifi_event_group;

static void wifi_event_handler(
    void *arg, 
    esp_event_base_t event_base,
    int32_t event_id, 
    void *event_data)

    {   
        // start wifi
        if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
        {
            ESP_LOGI(TAG, "Iniciando conexao WI-FI");
            esp_wifi_connect();
        }
        // caso desconecte e deu um retry na conexao
        else if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
        {

            wifi_event_sta_disconnected_t *event = event_data;

            xEventGroupClearBits(
                wifi_event_group,
                WIFI_CONNECTED_BIT
            );

            ESP_LOGW(TAG, "WI-FI desconectado. MOTIVO: %d", event->reason);

            ESP_LOG(TAG, "Reconectando...");

            esp_wifi_connect();
        }

        // mostrar IP e GATEWAY do wifi
        else if(event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
        {

            ip_event_got_ip_t *event = event_data;


            ESP_LOGI(TAG, "WI_FI conectado");

            ESP_LOGI(TAG, "IP ADRESS: " IPSTR, IP2STR(&event->ip_info.ip));

            ESP_LOGI(TAG, "GATEWAY: " IPSTR, IP2STR(&event->ip_info.gw));

            xEventGroupClearBits(
                wifi_event_group,
                WIFI_CONNECTED_BIT
            );
        }

        else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_LOST_IP)
        {
            xEventGroupClearBits(
                wifi_event_group,
                WIFI_CONNECTED_BIT
            );
        }

    }

void wifi_manager_init(void)
{
    ESP_LOGI(TAG, "Inicializando Wi-Fi Manager");

    ESP_ERROR_CHECK(nvs_flash_init());

    wifi_event_group = xEventGroupCreate();

    ESP_ERROR_CHECK(
        wifi_event_group != NULL
        ? ESP_OK : ESP_ERR_NO_MEM
    );

    ESP_ERROR_CHECK(esp_netif_init());

    ESP_ERROR_CHECK(
        esp_event_loop_create_default()
    );

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();

    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            WIFI_EVENT,
            ESP_EVENT_ANY_ID,
            wifi_event_handler,
            NULL
        )
    );

    ESP_ERROR_CHECK(
        esp_event_handler_register(
            IP_EVENT,
            ESP_EVENT_ANY_ID,
            wifi_event_handler,
            NULL
        )
    );

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = CONFIG_BLOCK_ADS_WIFI_SSID,
            .password = CONFIG_BLOCK_ADS_WIFI_PASSWORD,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK
        }
    };

    ESP_ERROR_CHECK(
        esp_wifi_set_mode(WIFI_MODE_STA)
    );

    ESP_ERROR_CHECK(
        esp_wifi_set_config(
            WIFI_IF_STA,
            &wifi_config
        )
    );

    ESP_ERROR_CHECK(esp_wifi_start());
}

bool wifi_manager_is_connected(void)
{
    return (xEventGroupClearBits(wifi_event_group) & WIFI_CONNECTED_BIT) != 0;
}

void wifi_manager_wait_for_ip(void)
{
    xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT,
        pdFALSE,
        pdTRUE,
        portMAX_DELAY
    );
}


