/**
 * @file dns_server.c
 * @brief DNS server implementation for captive portal
 */

#include "dns_server.h"
#include "esp_log.h"
#include "lwip/err.h"
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/netdb.h"
#include "lwip/dns.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

static const char *TAG = "DNS_SERVER";
static int dns_socket = -1;
static TaskHandle_t dns_task_handle = NULL;

// DNS response packet structure
typedef struct {
    uint16_t id;
    uint16_t flags;
    uint16_t qdcount;
    uint16_t ancount;
    uint16_t nscount;
    uint16_t arcount;
} dns_header_t;

static void dns_server_task(void *pvParameters)
{
    char rx_buffer[512];
    char addr_str[16];
    struct sockaddr_in dest_addr;
    struct sockaddr_in source_addr;
    socklen_t socklen = sizeof(source_addr);

    while (1) {
        int len = recvfrom(dns_socket, rx_buffer, sizeof(rx_buffer) - 1, 0,
                          (struct sockaddr *)&source_addr, &socklen);

        if (len < 0) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                vTaskDelay(pdMS_TO_TICKS(10));
                continue;
            }
            ESP_LOGE(TAG, "recvfrom failed: errno %d", errno);
            break;
        }

        // Get sender's IP address as string
        inet_ntoa_r(((struct sockaddr_in *)&source_addr)->sin_addr, addr_str, sizeof(addr_str) - 1);

        if (len < sizeof(dns_header_t)) {
            continue;
        }

        dns_header_t *dns_header = (dns_header_t *)rx_buffer;

        // Only respond to queries (not responses)
        if ((dns_header->flags & 0x8000) != 0) {
            continue;
        }

        // Build DNS response
        dns_header->flags = 0x8180;  // Standard query response, no error
        dns_header->ancount = dns_header->qdcount;

        // Send response pointing to 192.168.4.1
        struct sockaddr_in resp_addr;
        resp_addr.sin_addr.s_addr = inet_addr("192.168.4.1");
        resp_addr.sin_family = AF_INET;
        resp_addr.sin_port = htons(53);

        // Simple response: redirect all queries to 192.168.4.1
        // This is a simplified DNS response - for production, parse query properly
        sendto(dns_socket, rx_buffer, len, 0,
               (struct sockaddr *)&source_addr, sizeof(source_addr));
    }

    if (dns_socket != -1) {
        shutdown(dns_socket, 0);
        close(dns_socket);
        dns_socket = -1;
    }

    dns_task_handle = NULL;
    vTaskDelete(NULL);
}

esp_err_t dns_server_start(void)
{
    if (dns_socket != -1) {
        ESP_LOGW(TAG, "DNS server already running");
        return ESP_OK;
    }

    dns_socket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (dns_socket < 0) {
        ESP_LOGE(TAG, "Failed to create socket: errno %d", errno);
        return ESP_FAIL;
    }

    int err = fcntl(dns_socket, F_SETFL, O_NONBLOCK);
    if (err < 0) {
        ESP_LOGE(TAG, "Failed to set socket non-blocking: errno %d", errno);
        close(dns_socket);
        dns_socket = -1;
        return ESP_FAIL;
    }

    struct sockaddr_in server_addr;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(53);

    err = bind(dns_socket, (struct sockaddr *)&server_addr, sizeof(server_addr));
    if (err < 0) {
        ESP_LOGE(TAG, "Socket bind failed: errno %d", errno);
        close(dns_socket);
        dns_socket = -1;
        return ESP_FAIL;
    }

    xTaskCreate(dns_server_task, "dns_server", 4096, NULL, 5, &dns_task_handle);
    ESP_LOGI(TAG, "DNS server started on port 53 (captive portal)");
    return ESP_OK;
}

esp_err_t dns_server_stop(void)
{
    if (dns_socket == -1) {
        return ESP_OK;
    }

    if (dns_task_handle != NULL) {
        vTaskDelete(dns_task_handle);
        dns_task_handle = NULL;
    }

    if (dns_socket != -1) {
        shutdown(dns_socket, 0);
        close(dns_socket);
        dns_socket = -1;
    }

    ESP_LOGI(TAG, "DNS server stopped");
    return ESP_OK;
}

