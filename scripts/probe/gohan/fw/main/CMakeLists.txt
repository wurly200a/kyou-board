# PROBE_LEVEL: 0 = 今の構成(Wi-Fi・open_eth・SNTP)、1 = HTTPS と cJSON を足す、2 = さらにアクセスポイントと Web サーバ(phase12)
idf_component_register(SRCS "main.c" REQUIRES esp_eth esp_netif esp_wifi nvs_flash esp_event lwip esp_timer
                       esp_http_client esp-tls mbedtls json esp_http_server)
target_compile_definitions(${COMPONENT_LIB} PRIVATE PROBE_LEVEL=${PROBE_LEVEL})
if(PROBE_SECRETS)
  target_include_directories(${COMPONENT_LIB} PRIVATE ${PROBE_SECRETS})  # build/ の中(git 管理外)
  target_compile_definitions(${COMPONENT_LIB} PRIVATE PROBE_HAS_TARGET=1)
endif()
