#pragma once

#include <stdint.h>
#include "driver/gpio.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Configuration structure for incremental encoder
 */
typedef struct {
    gpio_num_t pin_a;           ///< Encoder channel A pin
    gpio_num_t pin_b;           ///< Encoder channel B pin
    gpio_num_t button_pin;      ///< Encoder button pin (optional, set to -1 if not used)
    uint32_t button_debounce_ms; ///< Button debounce time in milliseconds
} incremental_encoder_config_t;

/**
 * @brief Initialize incremental encoder
 * 
 * @param config Pointer to encoder configuration
 * @return esp_err_t ESP_OK on success
 */
esp_err_t incremental_encoder_init(const incremental_encoder_config_t *config);

/**
 * @brief Get current encoder count value
 * 
 * @return int32_t Current count value
 */
int32_t incremental_encoder_get_count(void);

/**
 * @brief Set encoder count to a specific value
 * 
 * @param count New count value
 */
void incremental_encoder_set_count(int32_t count);

/**
 * @brief Reset encoder count to zero
 */
void incremental_encoder_reset(void);

#ifdef __cplusplus
}
#endif
