#include "common.h"
#include "wifi_init.h"
#include "wifi_sniffer.h"
#include "fake_beacon.h"


void app_main(void)
{
  ESP_LOGI("MAIN", "Starting machine in the middle");
  wifi_init();
  start_display_task();
  start_channel_hopping_task();
  start_wifi_sniffer_task();
  // start_fake_beacon();

  while (1) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
