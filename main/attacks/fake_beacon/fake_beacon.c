#include "fake_beacon.h"

TaskHandle_t fake_beacon_task_handle = NULL;
int fake_beacon_continue = 0;

uint8_t beacon_raw[] = {
  // TODO
};

void attack() {
  while (fake_beacon_continue) { // Use the control flag
    if (xSemaphoreTake(wifi_mutex, portMAX_DELAY) == pdTRUE) {
      esp_err_t ret = esp_wifi_80211_tx(WIFI_IF_STA, beacon_raw, sizeof(beacon_raw), 0);
      xSemaphoreGive(wifi_mutex); // Release the mutex
      if (ret != ESP_OK) {
        ESP_LOGE("ATTACK", "Failed to send raw 802.11 frame: %s", esp_err_to_name(ret));
      }
    }
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  fake_beacon_task_handle = NULL;
  vTaskDelete(NULL);
}

void start_fake_beacon() {
  if (fake_beacon_task_handle == NULL) {
    fake_beacon_continue = 1;
    BaseType_t result = xTaskCreate(
      (TaskFunction_t) attack,
      "fake beacon attack",
      4096,
      NULL,
      5,
      &fake_beacon_task_handle
    );

    if (result == pdPASS) {
      ESP_LOGI("TASK", "fake beacon task started");
    } else {
      ESP_LOGI("TASK", "fake beacon task failed to start");
    }
  } else {
    ESP_LOGI("TASK", "fake beacon task is already running");
  }
}

void stop_fake_beacon() {
  if (fake_beacon_task_handle != NULL) {
    fake_beacon_continue = 0;
    ESP_LOGI("TASK", "fake beacon task ended");
  } else {
    ESP_LOGI("TASK", "fake beacon task is not running");
  }
}

