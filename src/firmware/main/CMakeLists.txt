idf_component_register(SRCS "main.cpp" "display_qemu.cpp" "display_oled.cpp" REQUIRES core ui esp_app_format esp_lcd esp_driver_i2c espressif__esp_lcd_qemu_rgb)
