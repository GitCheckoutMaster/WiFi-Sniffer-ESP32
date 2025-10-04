#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <stdint.h>
#include <string.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"

#define MAX_SSID_LENGTH 32
#define MAX_PROBES 30
#define MAX_APS 50
#define MAX_CLIENT 50

// 802.11 frame types
// #define WIFI_PKT_MGMT 0x00
// #define WIFI_PKT_CTRL 0x01
// #define WIFI_PKT_DATA 0x02

// management frame subtypes
#define WIFI_MGMT_BEACON       0x08
#define WIFI_MGMT_PROBE_REQ    0x04
#define WIFI_MGMT_PROBE_RESP   0x05
#define WIFI_MGMT_ASSOC_REQ    0x00
#define WIFI_MGMT_ASSOC_RESP   0x01
#define WIFI_MGMT_DEAUTH       0x0C
#define WIFI_MGMT_DISASSOC     0x0A

typedef struct {
  uint16_t frame_ctrl;
  uint16_t duration;
  uint8_t addr1[6]; // Destination
  uint8_t addr2[6]; // Source
  uint8_t addr3[6]; // BSSID
  uint16_t seq_ctrl;
} __attribute__((packed))wifi_ieee80211_hdr_t;

typedef struct {
  uint32_t total_packets;
  uint32_t beacon_packets;
  uint32_t probe_packets;
  uint32_t data_packets;
  uint32_t management_packets;
  uint32_t control_packets;
} packet_stats_t;

#endif