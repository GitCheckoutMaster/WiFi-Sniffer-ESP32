#ifndef WIFI_SNIFFER_H
#define WIFI_SNIFFER_H

#include "esp_wifi.h"
#include "common.h"

typedef struct {
  char ssid[33];
  uint8_t device_mac[6];
  uint32_t count;
  uint64_t last_seen;
} wifi_probe_req_t;

// typedef struct {
//   uint8_t bssid[6];
//   char ssid[MAX_SSID_LENGTH];
//   int8_t rssid;
//   uint8_t channel;
//   uint32_t pakcet_count;
//   uint64_t last_seen;
// } ap_info_t;

typedef struct {
  uint8_t client_mac[6];
  uint8_t ap_mac[6];
  char ap_ssid[33];
  uint32_t upload_packets;
  uint32_t download_packets;
  uint64_t last_seen;
  uint8_t last_rssi;
} client_connection_t;

void wifi_sniffer_packet_handler(void *buff, wifi_promiscuous_pkt_type_t type);
void wifi_sniffer_display_probe(void);
void wifi_sniffer_display_clients(void);
// void wifi_sniffer_display_beacon();

#endif