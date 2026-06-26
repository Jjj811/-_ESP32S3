#include "udp_stream.h"
#include "esp_log.h"
#include "lwip/sockets.h"

#define TAG "UDP"
#define UDP_IP   "172.20.10.3"
#define UDP_PORT 8888
#define PACKET_SIZE 1400  // 最优WiFi包大小

static int sock;
static struct sockaddr_in dest;

void udp_init(void)
{
    sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    dest.sin_family = AF_INET;
    dest.sin_port = htons(UDP_PORT);
    inet_pton(AF_INET, UDP_IP, &dest.sin_addr);
    ESP_LOGI(TAG, "UDP init OK");
}

void udp_send_frame(const uint8_t* data, size_t len)
{
    int sent = 0;
    while (sent < len)
    {
        int chunk = len - sent;
        if (chunk > PACKET_SIZE) chunk = PACKET_SIZE;
        sendto(sock, data + sent, chunk, 0, (struct sockaddr*)&dest, sizeof(dest));
        sent += chunk;
    }
}