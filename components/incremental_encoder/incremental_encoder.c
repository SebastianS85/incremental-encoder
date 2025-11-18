#include "incremental_encoder.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_err.h"

static const char *TAG = "incremental_encoder";

// State table for quadrature encoder decoding
// Returns: 0=no change, 1=CW, -1=CCW
static const int8_t state_table[16] = {
    0,  // 0000: no change
    -1, // 0001: CCW
    1,  // 0010: CW
    0,  // 0011: invalid
    1,  // 0100: CW
    0,  // 0101: no change
    0,  // 0110: invalid
    -1, // 0111: CCW
    -1, // 1000: CCW
    0,  // 1001: invalid
    0,  // 1010: no change
    1,  // 1011: CW
    0,  // 1100: invalid
    1,  // 1101: CW
    -1, // 1110: CCW
    0   // 1111: no change
};

// Private variables
static int32_t encoder_count = 0;
static uint8_t encoder_state = 0;
static QueueHandle_t encoder_event_queue = NULL;
static volatile int64_t last_button_press_time = 0;
static gpio_num_t pin_a_num;
static gpio_num_t pin_b_num;
static gpio_num_t button_pin_num;
static uint32_t button_debounce_time_us;

/* Rotary Encoder ISR Handler - Keep it minimal */
static void IRAM_ATTR encoder_isr_handler(void* arg)
{
    uint8_t pin_a = gpio_get_level(pin_a_num);
    uint8_t pin_b = gpio_get_level(pin_b_num);
    uint8_t state = (pin_a << 1) | pin_b;
    
    // Send to queue from ISR (don't process here)
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    xQueueSendFromISR(encoder_event_queue, &state, &xHigherPriorityTaskWoken);
    
    if (xHigherPriorityTaskWoken) {
        portYIELD_FROM_ISR();
    }
}

/* Button ISR Handler with debouncing */
static void IRAM_ATTR button_isr_handler(void* arg)
{
    int64_t current_time = esp_timer_get_time();
    
    // Debounce: ignore presses within configured time
    if ((current_time - last_button_press_time) < button_debounce_time_us) {
        return;
    }
    last_button_press_time = current_time;
    
    // Only reset on button release (rising edge, since we have pull-up)
    if (gpio_get_level(button_pin_num) == 1) {
        encoder_count = 0;
    }
}

/* Task to process encoder events from queue */
static void encoder_task(void *pvParameters)
{
    uint8_t new_state;
    int8_t transition_count = 0;
    
    while (1) {
        // Wait for state change from ISR
        if (xQueueReceive(encoder_event_queue, &new_state, pdMS_TO_TICKS(100)) == pdTRUE) {
            // Only process if state changed
            if (new_state != encoder_state) {
                // Combine old and new state
                uint8_t index = (encoder_state << 2) | new_state;
                int8_t action = state_table[index];
                
                // Count transitions (4 per detent)
                if (action == 1) {
                    transition_count++;
                    if (transition_count >= 4) {
                        encoder_count++;
                        transition_count = 0;
                    }
                } else if (action == -1) {
                    transition_count--;
                    if (transition_count <= -4) {
                        encoder_count--;
                        transition_count = 0;
                    }
                }
                
                encoder_state = new_state;
            }
        }
    }
}

esp_err_t incremental_encoder_init(const incremental_encoder_config_t *config)
{
    if (config == NULL) {
        ESP_LOGE(TAG, "Configuration cannot be NULL");
        return ESP_ERR_INVALID_ARG;
    }
    
    // Store configuration
    pin_a_num = config->pin_a;
    pin_b_num = config->pin_b;
    button_pin_num = config->button_pin;
    button_debounce_time_us = config->button_debounce_ms * 1000;
    
    // Create queue for encoder events
    encoder_event_queue = xQueueCreate(20, sizeof(uint8_t));
    if (encoder_event_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create encoder event queue");
        return ESP_ERR_NO_MEM;
    }
    
    ESP_LOGI(TAG, "Configuring incremental encoder on pins %d and %d", pin_a_num, pin_b_num);
    
    // Configure encoder pin A
    gpio_config_t io_conf_a = {
        .pin_bit_mask = (1ULL << pin_a_num),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    gpio_config(&io_conf_a);
    
    // Configure encoder pin B
    gpio_config_t io_conf_b = {
        .pin_bit_mask = (1ULL << pin_b_num),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    gpio_config(&io_conf_b);
    
    // Install GPIO ISR service
    gpio_install_isr_service(0);
    
    // Attach interrupt handlers
    gpio_isr_handler_add(pin_a_num, encoder_isr_handler, NULL);
    gpio_isr_handler_add(pin_b_num, encoder_isr_handler, NULL);
    
    // Initialize encoder state
    encoder_state = (gpio_get_level(pin_a_num) << 1) | gpio_get_level(pin_b_num);
    
    // Configure button if provided
    if (button_pin_num >= 0) {
        ESP_LOGI(TAG, "Configuring encoder button on pin %d", button_pin_num);
        
        gpio_config_t io_conf_btn = {
            .pin_bit_mask = (1ULL << button_pin_num),
            .mode = GPIO_MODE_INPUT,
            .pull_up_en = GPIO_PULLUP_ENABLE,
            .pull_down_en = GPIO_PULLDOWN_DISABLE,
            .intr_type = GPIO_INTR_ANYEDGE
        };
        gpio_config(&io_conf_btn);
        
        gpio_isr_handler_add(button_pin_num, button_isr_handler, NULL);
    }
    
    // Create encoder processing task
    BaseType_t result = xTaskCreate(encoder_task, "encoder_task", 3072, NULL, 10, NULL);
    if (result != pdPASS) {
        ESP_LOGE(TAG, "Failed to create encoder task");
        vQueueDelete(encoder_event_queue);
        return ESP_ERR_NO_MEM;
    }
    
    ESP_LOGI(TAG, "Incremental encoder initialized successfully");
    return ESP_OK;
}

int32_t incremental_encoder_get_count(void)
{
    return encoder_count;
}

void incremental_encoder_set_count(int32_t count)
{
    encoder_count = count;
}

void incremental_encoder_reset(void)
{
    encoder_count = 0;
}
