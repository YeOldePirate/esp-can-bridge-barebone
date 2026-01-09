#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

#include "esp_wifi.h"
#include "esp_now.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "driver/twai.h"

#include "espnow.h"
#define TAG "CAN_ESPNOW"

// CHANGE PER DEVICE
#define NODE_ID        1
#define ESPNOW_CHANNEL 6


uint8_t peer_mac[6] = {0x48, 0xCA, 0x43, 0x18, 0xB5, 0x24};

espnow_can_frame_t espnow_vcan_rx;
espnow_can_frame_t espnow_vcan_tx;

QueueHandle_t vcan_rx_queue = xQueueCreate(16, sizeof(espnow_can_frame_t));

void on_send(const uint8_t *mac_addr, esp_now_send_status_t status)
{
    ESP_LOGI(TAG, "Sent to %02X:%02X:%02X:%02X:%02X:%02X, status=%d",
        mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5],
        status);
}

void on_recv(const uint8_t *mac_addr, const uint8_t *data, int len)
{
    if(len != sizeof(espnow_can_frame_t)) return;

    memcpy(&espnow_vcan_rx, data, sizeof(espnow_vcan_rx));

    ESP_LOGI(TAG, "Received from %02X:%02X:%02X:%02X:%02X:%02X, frame id=%d",
        mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5],
        espnow_vcan_rx.can_id);

    xQueueSendFromISR(vcan_rx_queue, &espnow_vcan_rx, NULL);
    //esp_now_send(mac_addr, (uint8_t*)&pkt, sizeof(pkt)); //remains here for tasks
}

void SendVcanFrame(uint32_t can_id, uint8_t dlc, uint8_t *data)
{
    espnow_can_frame_t pkt;

    // fill the struct
    pkt.can_id = can_id;
    pkt.dlc = dlc;
    memcpy(pkt.data, data, dlc);
    pkt.flags = 0;        // example: set your flags
    pkt.origin = 1;       // device ID
    static uint16_t counter = 0;
    pkt.seq = counter++;

    // send over ESP-NOW
    esp_err_t res = esp_now_send(peer_mac, (uint8_t*)&pkt, sizeof(pkt));
    if(res == ESP_OK){
        ESP_LOGI(TAG,"Packet sent successfully: seq=%d", pkt.seq);
    }else{
        ESP_LOGW(TAG,"ESP-NOW send failed: %d", res);
    }
}

void espnow_init(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Lock channel
    ESP_ERROR_CHECK(esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE));

    // Disable power saving (IMPORTANT)
    ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));

    ESP_ERROR_CHECK(esp_now_init());

    esp_now_register_send_cb(on_send);
    esp_now_register_recv_cb(on_recv);

    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, peer_mac, 6);
    peer.channel = ESPNOW_CHANNEL;
    peer.encrypt = false;

    ESP_ERROR_CHECK(esp_now_add_peer(&peer));

    ESP_LOGI(TAG, "ESP-NOW initialized");
}

