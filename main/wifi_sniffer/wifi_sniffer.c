#include "wifi_sniffer.h"


QueueHandle_t packet_queue = NULL;
TaskHandle_t wifi_sniffer_task_handle = NULL;
wifi_probe_req_t discovered_probes[MAX_PROBES];
packet_stats_t packets_stat;
int probe_count = 0;

ap_info_t discovered_aps[MAX_APS];
int ap_count = 0;

client_connection_t discovered_clients[MAX_CLIENT];
int client_connection_count = 0;

uint64_t get_time_ms() {
  return esp_timer_get_time() / 1000;
}

void extract_ssid(uint8_t *payload, int len, char *ssid, int for_beacon) {
  uint8_t *ptr = payload;
  ptr += sizeof(wifi_ieee80211_hdr_t);

  if (for_beacon) {
    ptr += 12; // fixed parameters in beacon frame
  }

  int remaining = len - sizeof(wifi_ieee80211_hdr_t) - (for_beacon ? 12 : 0);

  while (remaining >= 2) {
    uint8_t id = ptr[0];
    uint8_t l = ptr[1];

    if (remaining < 2 + l) break;

    if (id == 0 && l > 0 && l <= 32) {
      // ssid
      strncpy(ssid, (char *)(ptr + 2), l);
      ssid[l] = '\0';
      break;
    }
    remaining -= 2 + l;
    ptr += 2 + l;
  }
}


void wifi_sniffer_beacon_handler(wifi_promiscuous_pkt_t *pkt) {
  wifi_ieee80211_hdr_t *header = (wifi_ieee80211_hdr_t *) pkt->payload;
  char ssid[33] = {0};

  extract_ssid(pkt->payload, pkt->rx_ctrl.sig_len, ssid, 1);

  // check if ap already exists
  for (int i = 0; i < ap_count; i++) {
    if (memcmp(discovered_aps[i].bssid, header->addr3, 6) == 0) {
      discovered_aps[i].pakcet_count++;
      discovered_aps[i].last_seen = get_time_ms();
      return;
    }
  }
  
  // add a new one of does not exists
  if (ap_count < MAX_APS && strlen(ssid) > 0) {
    strncpy(discovered_aps[ap_count].ssid, ssid, 32);
    memcpy(discovered_aps[ap_count].bssid, header->addr3, 6);
    discovered_aps[ap_count].last_seen = get_time_ms();
    discovered_aps[ap_count].pakcet_count = 1;
    discovered_aps[ap_count].rssid = pkt->rx_ctrl.rssi;
    discovered_aps[ap_count].channel = pkt->rx_ctrl.channel;
    
    ap_count++;
  }
  
}

void wifi_sniffer_data_frame_handler(wifi_promiscuous_pkt_t *pkt) {
  wifi_ieee80211_hdr_t *header = (wifi_ieee80211_hdr_t *) pkt->payload;
  
  uint8_t *dest = header->addr1;
  uint8_t *src = header->addr2;
  uint8_t *bssid = header->addr3;
  
  uint8_t *client_mac = NULL;
  int is_uploading = 0;
  
  if (!dest || !src || !bssid) {
    return;
  }
  
  if (memcmp(dest, bssid, 6) == 0) {
    // client is sending
    client_mac = src;
    is_uploading = 1;
  } else if (memcmp(src, bssid, 6) == 0) {
    // ap is sending
    client_mac = dest;
    is_uploading = 0;
  }
  
  if (client_mac == NULL || bssid == NULL) {
    return;
  }
  
  // update if existing
  for (int i = 0; i < client_connection_count; i++) {
    if (memcmp(discovered_clients[i].ap_mac, bssid, 6) == 0 && memcmp(discovered_clients[i].client_mac, client_mac, 6) == 0) {
      if (is_uploading) {
        discovered_clients[i].upload_packets++;
      } else {
        discovered_clients[i].download_packets++;
      }
      discovered_clients[i].last_rssi = pkt->rx_ctrl.rssi;
      discovered_clients[i].last_seen = get_time_ms();
      return;
    }
  }
  
  // add a new one
  if (client_connection_count < MAX_CLIENT) {
    memcpy(discovered_clients[client_connection_count].ap_mac, bssid, 6);
    memcpy(discovered_clients[client_connection_count].client_mac, client_mac, 6);
    discovered_clients[client_connection_count].download_packets = is_uploading ? 0 : 1; 
    discovered_clients[client_connection_count].upload_packets = is_uploading ? 1 : 0; 
    discovered_clients[client_connection_count].last_seen = get_time_ms();
    discovered_clients[client_connection_count].last_rssi = pkt->rx_ctrl.rssi;
    
    if (ap_count > 0) {
      for (int j = 0; j < ap_count; j++) {
        if (memcmp(discovered_aps[j].bssid, bssid, 6) == 0) {
          strncpy(discovered_clients[client_connection_count].ap_ssid, discovered_aps[j].ssid, 32);
          break;
        }
      }
    }
    client_connection_count ++;
  }
}

void wifi_sniffer_probe_req_handler(wifi_promiscuous_pkt_t *pkt) {
  wifi_ieee80211_hdr_t *header = (wifi_ieee80211_hdr_t *) pkt->payload;
  char ssid[33] = {0};

  extract_ssid(pkt->payload, pkt->rx_ctrl.sig_len, ssid, 0);

  // check if probe already exists
  for (int i = 0; i < probe_count; i++) {
    if (strcmp(discovered_probes[i].ssid, ssid) == 0) {
      discovered_probes[i].count++;
      discovered_probes[i].last_seen = get_time_ms();
      return;
    }
  }
  
  // add new one
  if (probe_count < MAX_PROBES && strlen(ssid) > 0) {
    strncpy(discovered_probes[probe_count].ssid, ssid, 32);
    memcpy(discovered_probes[probe_count].device_mac, header->addr2, 6);
    discovered_probes[probe_count].count = 1;
    discovered_probes[probe_count].last_seen = get_time_ms();
    probe_count++;
  }
}

void wifi_sniffer_packet_handler(void *buff, wifi_promiscuous_pkt_type_t type) {
  wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *) buff;

  queued_pkt_t packet;
  packet.len = pkt->rx_ctrl.sig_len > MAX_QUEUED_PAYLOAD ? MAX_QUEUED_PAYLOAD : pkt->rx_ctrl.sig_len;
  packet.rssi = pkt->rx_ctrl.rssi;
  packet.channel = pkt->rx_ctrl.channel;
  memcpy(packet.payload, pkt->payload, packet.len);
  xQueueSendFromISR(packet_queue, &packet, NULL);
}

void wifi_sniffer_processing_task(void *pv) {
  queued_pkt_t packet;
  while (1) {
    if (xQueueReceive(packet_queue, &packet, portMAX_DELAY) == pdTRUE) {
      wifi_promiscuous_pkt_t pkt;
      pkt.rx_ctrl.sig_len = packet.len;
      pkt.rx_ctrl.rssi = packet.rssi;
      pkt.rx_ctrl.channel = packet.channel;
      memcpy(pkt.payload, packet.payload, packet.len);
      
      packets_stat.total_packets++;
      
      wifi_ieee80211_hdr_t *header = (wifi_ieee80211_hdr_t *) pkt.payload;
      uint16_t frame_ctrl = header->frame_ctrl;
      uint8_t frame_type = (frame_ctrl >> 2) & 0x03;
      uint8_t frame_subtype = (frame_ctrl >> 4) & 0x0F;

      switch (frame_type) {
        case WIFI_PKT_MGMT:
          packets_stat.management_packets++;
          if (frame_subtype == WIFI_MGMT_BEACON) {
            packets_stat.beacon_packets++;
            wifi_sniffer_beacon_handler(&pkt);
          } else if (frame_subtype == WIFI_MGMT_PROBE_REQ) {
            packets_stat.probe_packets++;
            wifi_sniffer_probe_req_handler(&pkt);
          }
          break;

        case WIFI_PKT_DATA:
          packets_stat.data_packets++;
          wifi_sniffer_data_frame_handler(&pkt);
          break;
      }
    }
  }
}

void start_wifi_sniffer_task(void) {
  if (wifi_sniffer_task_handle == NULL) {
    BaseType_t result = xTaskCreate(
      wifi_sniffer_processing_task,
      "wifi_sniffer",
      4096,
      NULL,
      5,
      &wifi_sniffer_task_handle
    );
    
    if (result == pdPASS) {
      ESP_LOGI("TASK", "WiFi sniffer task started");
    } else {
      ESP_LOGI("TASK", "WiFi sniffer task failed to start");
    }
  } else {
    ESP_LOGI("TASK", "WiFi sniffer task is already running");
  }
}

void stop_wifi_sniffer_task(void) {
  if (wifi_sniffer_task_handle != NULL) {
    vTaskDelete(wifi_sniffer_task_handle);
    wifi_sniffer_task_handle = NULL;
    ESP_LOGI("TASK", "WiFi sniffer task stopped");
  } else {
    ESP_LOGI("TASK", "WiFi sniffer task is not running");
  }
}

// void wifi_sniffer_packet_handler(void *buff, wifi_promiscuous_pkt_type_t type) {
//   // complete data of wifi packet (pointer)
//   wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *) buff;
//   // this extracts the header from the packet through structure becuase wifi_ieee80211_hdr_t structure have a specific size and by converting the payload of the packet to that structure pointer it only takes header and strips the other part of the payload
//   wifi_ieee80211_hdr_t *header = (wifi_ieee80211_hdr_t *) pkt->payload;
  
//   packets_stat.total_packets ++;
  
//   // first 16 bits (2 bytes) of the payload are frame control bytes
//   uint16_t frame_ctrl = header->frame_ctrl;
//   // then move right two bits and the take the first two bits after that (0x03 = 00000011) 
//   uint8_t frame_type = (frame_ctrl >> 2) & 0x03;
//   uint8_t frame_subtype = (frame_ctrl >> 4) & 0x0F;
  
//   switch (frame_type) {
//     case WIFI_PKT_MGMT:
//       packets_stat.management_packets++;
//       if (frame_subtype == WIFI_MGMT_BEACON) {
//           packets_stat.beacon_packets++;
//           wifi_sniffer_beacon_handler(pkt);
//         } 
//         else if (frame_subtype == WIFI_MGMT_PROBE_REQ) {
//           packets_stat.probe_packets++;
//           wifi_sniffer_probe_req_handler(pkt);
//         }
//         break;
        
//     case WIFI_PKT_DATA:
//       packets_stat.data_packets++;
//       wifi_sniffer_data_frame_handler(pkt);
//       break;
//   }
// }
  
void wifi_sniffer_display_probe() {
  printf("\n=== Probe Request Statistics ===\n");
  uint64_t current_time = get_time_ms();
    
  for (int i = 0; i < probe_count; i++) {
    if ((current_time - discovered_probes[i].last_seen) < 30000) {
      printf("%-32s %02X:%02X:%02X:%02X:%02X:%02X %-8lu %llu sec ago\n",
        discovered_probes[i].ssid,
        discovered_probes[i].device_mac[0], discovered_probes[i].device_mac[1],
        discovered_probes[i].device_mac[2], discovered_probes[i].device_mac[3],
        discovered_probes[i].device_mac[4], discovered_probes[i].device_mac[5],
        discovered_probes[i].count,
        (current_time - discovered_probes[i].last_seen) / 1000
      );
    }
  }
  printf("\n");
}

void sanitize_ssid(char *ssid) {
    for (int i = 0; ssid[i] != '\0'; i++) {
        unsigned char c = (unsigned char)ssid[i];
        if (c < 32 || c > 126) {  // non-printable
            ssid[i] = '.';
        }
    }
}

void wifi_sniffer_display_clients() {
  printf("\n=== Client Connections ===\n");
  uint64_t current_time = get_time_ms();
  
  for (int i = 0; i < client_connection_count; i++) {
    char safe_ssid[33];
    strncpy(safe_ssid, discovered_clients[i].ap_ssid, 32);
    sanitize_ssid(safe_ssid);
    uint64_t age_ms = current_time - discovered_clients[i].last_seen;
    if (age_ms < 30000) { // show only recent clients (30s)
      printf("%02X:%02X:%02X:%02X:%02X:%02X <-> %02X:%02X:%02X:%02X:%02X:%02X  %-32s  up:%-6lu down:%-6lu  RSSI:%3d  %llu sec ago\n",
        discovered_clients[i].client_mac[0], discovered_clients[i].client_mac[1],
        discovered_clients[i].client_mac[2], discovered_clients[i].client_mac[3],
        discovered_clients[i].client_mac[4], discovered_clients[i].client_mac[5],

        discovered_clients[i].ap_mac[0], discovered_clients[i].ap_mac[1],
        discovered_clients[i].ap_mac[2], discovered_clients[i].ap_mac[3],
        discovered_clients[i].ap_mac[4], discovered_clients[i].ap_mac[5],

        safe_ssid[0] ? safe_ssid : "<hidden>",
        (unsigned long) discovered_clients[i].upload_packets,
        (unsigned long) discovered_clients[i].download_packets,
        (int) discovered_clients[i].last_rssi,
        (unsigned long long) (age_ms / 1000)
      );
    }
  }
  printf("\n");
}

void wifi_sniffer_display_beacon() {
    printf("\n=== Beacon Statistics ===\n");
    uint64_t current_time = get_time_ms();
  
    for (int i = 0; i < ap_count; i++) {
        if ((current_time - discovered_aps[i].last_seen) < 30000) {
            printf("%-32s %02X:%02X:%02X:%02X:%02X:%02X  Ch:%-2d  RSSI:%-4d  %lu pkts  %llu sec ago\n",
              discovered_aps[i].ssid[0] ? discovered_aps[i].ssid : "<hidden>",
              discovered_aps[i].bssid[0], discovered_aps[i].bssid[1],
              discovered_aps[i].bssid[2], discovered_aps[i].bssid[3],
              discovered_aps[i].bssid[4], discovered_aps[i].bssid[5],
              discovered_aps[i].channel,
              discovered_aps[i].rssid,
              discovered_aps[i].pakcet_count,
        (current_time - discovered_aps[i].last_seen) / 1000
      );
    }
  }
  printf("\n");
}

