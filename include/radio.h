// Wi-Fi / ESP-NOW setup shared by both boards.
#pragma once

#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include <esp_idf_version.h>
#include "config.h"

static const uint8_t BROADCAST_ADDR[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Station mode, never connected to an access point, fixed channel,
// no power saving (power save adds tens of ms of latency).
inline bool radio_begin() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    esp_wifi_set_ps(WIFI_PS_NONE);
    esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
    return esp_now_init() == ESP_OK;
}

// Adds the broadcast peer and sets its PHY rate. Packets are sent to the
// broadcast address on purpose: broadcast has no ACK and no retries, so a
// lost packet is simply lost instead of arriving late.
inline bool radio_add_broadcast_peer() {
    esp_now_peer_info_t peer = {};
    memcpy(peer.peer_addr, BROADCAST_ADDR, 6);
    peer.channel = WIFI_CHANNEL;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;   // ESP-NOW encryption only works for unicast; we use AES-CTR instead
    if (esp_now_add_peer(&peer) != ESP_OK) return false;

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 4, 0)
    esp_now_rate_config_t rate = {};
    rate.phymode = WIFI_PHY_MODE_11G;
    rate.rate = ESPNOW_PHY_RATE;
    rate.ersu = false;
    rate.dcm = false;
    esp_now_set_peer_rate_config(BROADCAST_ADDR, &rate);
#else
    esp_wifi_config_espnow_rate(WIFI_IF_STA, ESPNOW_PHY_RATE);
#endif
    return true;
}
