#include "common.h"
#include "wifi_init.h"
#include "wifi_sniffer.h"


void app_main(void)
{
  ESP_LOGI("MAIN", "Starting machine in the middle");
  wifi_init();
  start_display_task();
  start_channel_hopping_task();

  while (1) {
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}
