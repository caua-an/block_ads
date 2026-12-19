#include "esp_log.h"
#include "esp_system.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "wifi_manager.h"
#include "dns_server.h"

static const char *TAG = "BLOCK_ADS";

void app_main(void)
{
    ESP_LOGI(TAG, "Iniciando Block Ads");

    wifi_manager_init();

    ESP_LOGI(TAG, "Aguardando conexao com WI-FI");

    wifi_manager_wait_for_ip();

    ESP_LOGI(TAG, "Rede disponivel");

    dns_server_start();

    while (1)
    {
        ESP_LOGI(TAG, "WI-FI: %s | Heap Livre: %lu bytes", wifi_manager_is_connected() ? "Conectado" : "Desconectado", (unsigned long)esp_get_free_heap_size());

        vTaskDelay(pdMS_TO_TICKS(5000));
    }
    
}
