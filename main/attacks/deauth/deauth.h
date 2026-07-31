#ifndef DEAUTH_H
#define DEAUTH_H

#include "common.h"
#include "esp_wifi.h"

extern SemaphoreHandle_t wifi_mutex;

void deauth_attack_start(uint8_t *target_mac);
void deauth_attack_stop(void);

#endif