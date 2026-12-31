idf_component_register(
  SRCS
    "main.cpp"
    "display_qemu.cpp"
    "display_oled.cpp"
    "gohan.cpp"
    "home_web.cpp"
    "input.cpp"
    "net.cpp"
    "rules_data.cpp"
    "setup_dns.cpp"
    "setup_mode.cpp"
    "setup_web.cpp"
    "storage_nvs.cpp"
    "watchdog.cpp"
    "web_util.cpp"
  # 収集ルールのデータ(ADR-0026)
  EMBED_TXTFILES
    "../../rules/default.rules"
  # 初期設定のページ(REQ-012)と、設定画面(REQ-014、REQ-015)
  EMBED_FILES
    "pages/garbage.html"
    "pages/home.html"
    "pages/wifi.html"
  REQUIRES
    core
    ui
    esp_app_format
    esp_lcd
    esp_driver_i2c
    esp_driver_gpio
    esp_driver_uart
    esp_eth
    esp_wifi
    nvs_flash
    esp_netif
    esp_event
    esp_system
    esp_timer
    esp_http_client
    esp_http_server
    esp-tls
    mbedtls
    lwip
    espressif__esp_lcd_qemu_rgb
    espressif__mdns
)

# go-han の接続先とトークン(REQ-010、ADR-0024): scripts/run.sh build が .env.local から build/secrets/ に gohan_credentials.h を作り、
# -D KYOU_SECRETS_DIR で渡す。渡されなければ(idf.py を直接使ったとき)、空の値のヘッダを使う(go-han を使わない)。
# Wi-Fi の認証情報はファームウェアに入れない。本体で設定する(REQ-012)
if(KYOU_SECRETS_DIR AND EXISTS "${KYOU_SECRETS_DIR}/gohan_credentials.h")
  target_include_directories(${COMPONENT_LIB} PRIVATE "${KYOU_SECRETS_DIR}")
else()
  file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/secrets/gohan_credentials.h"
       "#pragma once\n#define KYOU_GOHAN_URL \"\"\n#define KYOU_GOHAN_TOKEN \"\"\n")
  target_include_directories(${COMPONENT_LIB} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/secrets")
endif()
