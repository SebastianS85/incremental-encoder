idf_component_register(SRCS "incremental_encoder.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver esp_timer freertos)
