#ifndef FAKE_BEACON_H
#define FAKE_BEACON_H

#include "common.h"
#include "esp_wifi.h"

extern SemaphoreHandle_t wifi_mutex;

void start_fake_beacon();
void stop_fake_beacon();

#endif
