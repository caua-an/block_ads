#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <errno.h>
#include <unistd.h>
#include <sys/time.h>

#include "dns_server.h"
#include "wifi_manager.h"

#include "esp_log.h"
#include "esp_err.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "lwip/sockets.h"
#include "lwip/inet.h"

#define DNS_PORT 53
#define DNS_MAX_PACKET_SIZE 512
#define DNS_HEADER_SIZE 12
#define DNS_MAX_DOMAIN_SIZE 256

static const char *TAG = "DNS_SERVER";

// converte 2bytes para u inteiro de 16bits
static uint16_t read_u16(const uint8_t *data)
{
    return ((uint16_t)data[0] << 8) | data[1];
}

// ignora os 12 primeros bytes, copia os char, add pontos entre os segmentos e finaliza com \0
static bool dns_parse_question(
    const uint8_t *packet,
    size_t packet_len,
    char *domain,
    uint16_t *qtype)
{
    if (packet_len < DNS_HEADER_SIZE)
        return false;


    // aceitar apenas consultas padroes dns
    if (packet[2] & 0xF8)
        return false;

    // verificar se ha apenas um pergunta no cabecario da msg DNS 1000
    if (read_u16(packet+4)!= 1 || read_u16(packet+6) != 0 || read_u16(packet+8) != 0 || read_u16(packet+10) != 0)
        return false;

    

    size_t pos = DNS_HEADER_SIZE;
    size_t domain_pos = 0;

    while (1)
    {
        if(pos >= packet_len)
        return false;

        uint8_t label_len = packet[pos++];

        if (label_len == 0)
            break;

        if(label_len >63 || pos + label_len > packet_len)
            return false;

        size_t separator = domain_pos > 0 ? 1 : 0;

        if (domain_pos + separator + label_len >= DNS_MAX_DOMAIN_SIZE)
            return false;
        
        if (domain_pos > 0)
            domain[domain_pos++] = '.';



        for (size_t i = 0; i < label_len; i++){
            uint8_t ch = packet[pos++];

            // vai denstrinchando a label do dominio
            domain[domain_pos++] = (ch >= 33 && ch <= 126 && ch != '.') ? (char)ch : '?';
        }

    }

    if (pos - DNS_HEADER_SIZE > 255)
        return false;
    
    if (domain_pos == 0)
        domain[domain_pos++] = '.';

    domain[domain_pos] = '\0';

    // QTYPE e QCLASS
    if (pos + 4 != packet_len)
        return false;
    
    *qtype = read_u16(packet+pos);

    return true;

}
// abre um sock, faz um timeout, crie o adress do server, dale bind do server com o cliente e fecha o sock
static  void dns_server_task(void *arg)
{
    uint8_t packet[DNS_MAX_PACKET_SIZE + 1];
    char domain[DNS_MAX_DOMAIN_SIZE];

    while (1)
    {
        wifi_manager_wait_for_ip();

        int sock = socket(
            AF_INET,
            SOCK_DGRAM,
            IPPROTO_UDP
        );

        if (sock < 0)
        {
            ESP_LOGE(TAG, "Erro ao criar socket");

            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }

        struct timeval timeout = {
            .tv_sec = 1,
            .tv_usec = 0
        };

        if (setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0){
            ESP_LOGE(TAG, "Erro ao configurar timeout");
            close(sock);

            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }
        // struct do endereco do server dns: ipv4, porta e um endereco 0.0.0.0
        struct sockaddr_in server_adrr = {
            .sin_family = AF_INET,
            .sin_port = htons(DNS_PORT),
            .sin_addr.s_addr = htonl(INADDR_ANY)
        };
        
        // verifica se o bind deu certo 
        if (bind(sock, (struct sockaddr *)&server_adrr, sizeof(server_adrr)) < 0)
        {
            ESP_LOGE(TAG, "Erro no bind: %d", errno);
            close(sock);

            vTaskDelay(pdMS_TO_TICKS(1000));
            continue;
        }


        ESP_LOGI(TAG, "Servidor DNS ativo na porta %d" , DNS_PORT);


        while (wifi_manager_is_connected())
        {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);

            int len = recvfrom(
                sock,
                packet,
                sizeof(packet),
                0,
                (struct sockaddr *)&client_addr,
                &client_len
            );

            if (len >= 0){
                ESP_LOGI(TAG, "Pacote recebido: %d bytes", len);
            }

            if (len<0)
            {
                if (errno == EAGAIN || errno == EWOULDBLOCK)
                    continue;
                
                ESP_LOGW(TAG, "Erro na recepcao: %d", errno);
                break;
            }

            if (len > DNS_MAX_PACKET_SIZE)
                continue;
            
            uint16_t qtype;
            
            if (!dns_parse_question(packet, (size_t)len, domain, &qtype))
            {
                ESP_LOGW(TAG, "Consulta DNS invalida");
                continue;
            }

            ESP_LOGI(TAG, "Dominio: %s | QTYPE: %u", domain, (unsigned)qtype);


            // preservar o transaction id e o bit RD
            packet[2] = 0x80 | (packet[2] & 0x01);
            packet[3] = 0x02;

            ESP_LOGI(TAG, "Flags da resposta: 0x%02X 0x%02X", (unsigned)packet[2], (unsigned)packet[3]);

            int sent = sendto(sock, packet, len, 0, (struct sockaddr *)&client_addr, client_len);
            if (sent != len)
                ESP_LOGW(TAG, "Erro ao enviar a resposta");
            
        }

        close(sock);

        ESP_LOGW(TAG, "Socket DNS encerrado");

        vTaskDelay(pdMS_TO_TICKS(1000));
        
    }
    
}

// starta o servidor
void dns_server_start(void){
    BaseType_t result = xTaskCreate(
        dns_server_task,
        "dns_server",
        4096,
        NULL,
        5,
        NULL
    );

    ESP_ERROR_CHECK(result == pdPASS ? ESP_OK : ESP_ERR_NO_MEM);
}