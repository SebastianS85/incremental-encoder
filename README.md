| Supported Targets | ESP32 | ESP32-C2 | ESP32-C3 | ESP32-C6 | ESP32-H2 | ESP32-P4 | ESP32-S2 | ESP32-S3 |
| ----------------- | ----- | -------- | -------- | -------- | -------- | -------- | -------- | -------- |

# Incremental Encoder Component for ESP-IDF

A robust, interrupt-driven rotary encoder library for ESP32 series microcontrollers with optional push button support.

## Features

- ✅ **Interrupt-driven quadrature decoding** using state table for reliable direction detection
- ✅ **Queue-based architecture** - minimal ISR processing prevents system crashes on fast rotation
- ✅ **Hardware debouncing** via state table validation
- ✅ **Detent counting** - one count per mechanical click (4 quadrature transitions)
- ✅ **Optional push button** with configurable debounce timing
- ✅ **Reusable component** - clean API for easy integration
- ✅ **No external components required** - uses internal pull-ups

## Hardware Setup

### Required Connections

```
Rotary Encoder       ESP32
--------------      -------
CLK (A)      →      GPIO 21
DT (B)       →      GPIO 20
SW (Button)  →      GPIO 35 (optional)
GND          →      GND
```

**Note:** The component uses internal pull-up resistors. No external resistors or level shifters needed for standard 3.3V encoders.

### Compatible Encoders

- Mechanical rotary encoders with quadrature output
- KY-040 rotary encoder modules
- Most standard incremental encoders with open-collector/open-drain outputs

## Software Setup

### Installation

1. Copy the `components/incremental_encoder` directory to your project's `components/` folder
2. Add the component to your main `CMakeLists.txt`:

```cmake
idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS "."
                       REQUIRES incremental_encoder)
```

### Basic Usage

```c
#include "incremental_encoder.h"

void app_main(void)
{
    // Configure encoder
    incremental_encoder_config_t config = {
        .pin_a = 21,
        .pin_b = 20,
        .button_pin = 35,           // Set to -1 if not used
        .button_debounce_ms = 50
    };
    
    // Initialize
    incremental_encoder_init(&config);
    
    // Read count anytime
    int32_t count = incremental_encoder_get_count();
    
    // Reset counter
    incremental_encoder_reset();
    
    // Set specific value
    incremental_encoder_set_count(100);
}
```

## API Reference

### Configuration Structure

```c
typedef struct {
    gpio_num_t pin_a;               // Encoder channel A pin
    gpio_num_t pin_b;               // Encoder channel B pin
    gpio_num_t button_pin;          // Button pin (-1 to disable)
    uint32_t button_debounce_ms;    // Button debounce time in ms
} incremental_encoder_config_t;
```

### Functions

| Function | Description |
|----------|-------------|
| `incremental_encoder_init(config)` | Initialize encoder with configuration |
| `incremental_encoder_get_count()` | Get current count value |
| `incremental_encoder_set_count(value)` | Set count to specific value |
| `incremental_encoder_reset()` | Reset count to zero |

## How It Works

### State Table Decoding

The component uses a 16-entry lookup table for quadrature decoding:

- Combines previous and current pin states into 4-bit index
- Returns +1 for clockwise, -1 for counter-clockwise, 0 for invalid transitions
- Automatically filters electrical noise and bounce

### Queue-Based Processing

- **ISR**: Only reads pins and queues state changes (fast, safe)
- **Task**: Processes state table, counts transitions, updates counter
- **Result**: No ISR overload, even with very fast rotation

### Detent Counting

- Counts 4 quadrature transitions per detent
- One increment/decrement per mechanical click
- Prevents multiple counts from electrical bounce

## Build and Flash

```bash
# Set target (example for ESP32-S3)
idf.py set-target esp32s3

# Build project
idf.py build

# Flash and monitor
idf.py -p COM3 flash monitor
```

## Example Output

```
I (320) main: Starting Incremental Encoder Application
I (330) incremental_encoder: Configuring incremental encoder on pins 21 and 20
I (340) incremental_encoder: Configuring encoder button on pin 35
I (350) incremental_encoder: Incremental encoder initialized successfully
I (1240) main: Encoder count: 1
I (1580) main: Encoder count: 2
I (2120) main: Encoder count: 3
I (2890) main: Encoder count: 2
I (3450) main: Button pressed - Counter reset!
```

## Troubleshooting

### Counter not changing
- Verify pin connections
- Check encoder is powered (if active)
- Swap pin A and B if direction is inverted

### Too many counts per click
- Adjust transitions-per-detent (currently 4)
- Some encoders use 2 transitions per detent

### System crashes on fast rotation
- Already handled by queue architecture
- Increase queue size in `incremental_encoder.c` if needed (currently 20)

### Button not working
- Ensure `button_pin` is not -1
- Check button is connected between pin and GND
- Increase debounce time if needed

## Pin Configuration

Pins are configurable via the config structure. Default example uses:
- GPIO 21: Encoder A
- GPIO 20: Encoder B  
- GPIO 35: Button (input-only on some ESP32 variants)

**Note:** GPIO 35-39 are input-only on ESP32, but work fine for this application.

## License

This project is in the Public Domain (or CC0 licensed, at your option).

## Contributing

Contributions welcome! Please open an issue or pull request on GitHub.
