#include "wifi_init.h"
#include "wifi_sniffer.h"

const char *TAG = "WiFi Initialization";
SemaphoreHandle_t wifi_mutex;

static uint8_t current_channel = 1;
static const uint8_t channels[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
static const int channel_count = sizeof(channels) / sizeof(channels[0]);
int channel_hopping_continue = 1;
TaskHandle_t hopping_task_handle = NULL;

int display_continue = 1;
TaskHandle_t display_task_handle = NULL;

void wifi_init(void) {
  esp_err_t ret = nvs_flash_init();
  if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    ESP_ERROR_CHECK(nvs_flash_erase());
    ret = nvs_flash_init();
  }
  ESP_ERROR_CHECK(ret);

  // initialize the network interface
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());

  // initialize wifi
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&cfg));
  ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_start());
  
  // set monitor mode
  ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));

  // creating the queue to store the packets 
  packet_queue = xQueueCreate(20, sizeof(queued_pkt_t));
  // a callback function that gets called everytime when packet gets captured
  ESP_ERROR_CHECK(esp_wifi_set_promiscuous_rx_cb(wifi_sniffer_packet_handler));

  // capture all packets
  wifi_promiscuous_filter_t filter = {
    .filter_mask = WIFI_PROMIS_FILTER_MASK_ALL,
  };
  ESP_ERROR_CHECK(esp_wifi_set_promiscuous_filter(&filter));

  // acts as a shared memory to prevent race situations to access data
  // ex. you are saving AP data in a shared array and at the same time someone reads that array, it can get currupted data. This function creates a mutex just like React
  wifi_mutex = xSemaphoreCreateMutex();
  
  ESP_LOGI(TAG, "WiFi monitor mode initialized to capture all packets...");
}

void wifi_channel_hopping_task(void *pvPrarameters) {
  while (channel_hopping_continue) {
    if (xSemaphoreTake(wifi_mutex, portMAX_DELAY) == pdTRUE) {
      current_channel = channels[rand() % channel_count];
      esp_wifi_set_channel(current_channel, WIFI_SECOND_CHAN_NONE);
      ESP_LOGI(TAG, "Switched to channel %d", current_channel);
      xSemaphoreGive(wifi_mutex);
    }
    vTaskDelay(pdMS_TO_TICKS(2000)); // stay on channel for 2 seconds
  }
  hopping_task_handle = NULL;
  vTaskDelete(NULL);
}

void start_channel_hopping_task(void) {
  if (hopping_task_handle == NULL) {
    channel_hopping_continue = 1;
    BaseType_t result = xTaskCreate(
      wifi_channel_hopping_task,
      "channel_hopping",
      4096,
      NULL,
      5,
      &hopping_task_handle
    );

    if (result == pdPASS) {
      ESP_LOGI("TASK", "hopping task started");
    } else {
      ESP_LOGI("TASK", "hopping task failed to start");
    }
  } else {
    ESP_LOGI("TASK", "hopping task is already running");
  }
}

void stop_channel_hopping_task(void) {
  if (hopping_task_handle != NULL) {
    channel_hopping_continue = 0;
    ESP_LOGI("TASK", "hopping task ended");
  } else {
    ESP_LOGI("TASK", "hopping task is not running");
  }
}

void display_task(void *pvPrarameters) {
  while (display_continue) {
    vTaskDelay(pdMS_TO_TICKS(5000));
    wifi_sniffer_display_probe();
    wifi_sniffer_display_clients();
    wifi_sniffer_display_beacon();
  }
  display_task_handle = NULL;
  vTaskDelete(NULL);
}

void start_display_task(void) {
  if (display_task_handle == NULL) {
    display_continue = 1;
    BaseType_t result = xTaskCreate(
      display_task,
      "display stats",
      4096,
      NULL,
      5,
      &display_task_handle
    );

    if (result == pdPASS) {
      ESP_LOGI("TASK", "display task started");
    } else {
      ESP_LOGI("TASK", "display task failed to start");
    }
  } else {
    ESP_LOGI("TASK", "display task is already running");
  }
}

void stop_display_task(void) {
  if (display_task_handle != NULL) {
    display_continue = 0;
    ESP_LOGI("TASK", "display task ended");
  } else {
    ESP_LOGI("TASK", "display task is not running");
  }
}