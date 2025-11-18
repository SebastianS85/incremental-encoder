/* Incremental Encoder Example

   This example code is in the Public Domain (or CC0 licensed, at your option.)

   Unless required by applicable law or agreed to in writing, this
   software is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
   CONDITIONS OF ANY KIND, either express or implied.
*/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "incremental_encoder.h"

static const char *TAG = "main";

void app_main(void)
{
    ESP_LOGI(TAG, "Starting Incremental Encoder Application");
    
    // Configure encoder
    incremental_encoder_config_t encoder_config = {
        .pin_a = 21,
        .pin_b = 20,
        .button_pin = 35,
        .button_debounce_ms = 50
    };
    
    // Initialize encoder
    esp_err_t ret = incremental_encoder_init(&encoder_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize encoder");
        return;
    }
    
    // Monitor encoder count
    int32_t last_count = 0;
    while (1) {
        int32_t current_count = incremental_encoder_get_count();
        
        if (current_count != last_count) {
            if (current_count == 0 && last_count != 0) {
                ESP_LOGI(TAG, "Button pressed - Counter reset!");
            } else {
                ESP_LOGI(TAG, "Encoder count: %ld", current_count);
            }
            last_count = current_count;
        }
        
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

