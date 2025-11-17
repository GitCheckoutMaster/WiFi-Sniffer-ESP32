#ifndef WIFI_INIT_H
#define WIFI_INIT_H

#include "nvs_flash.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "common.h"

extern SemaphoreHandle_t wifi_mutex;

void wifi_init(void);
void start_channel_hopping_task(void);
void start_display_task(void);

#endif