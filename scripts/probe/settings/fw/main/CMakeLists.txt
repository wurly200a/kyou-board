# PROBE_LEVEL: 0 = 今の製品に近い構成、1 = アクセスポイントと設定画面を足す、2 = さらに mDNS(idf_component.yml は probe-settings-fw が置く)
idf_component_register(SRCS "main.c" REQUIRES esp_eth esp_netif esp_wifi nvs_flash esp_event lwip esp_timer
                       esp_http_client esp-tls mbedtls json esp_http_server
                       EMBED_FILES "${PROBE_PAGE}")
target_compile_definitions(${COMPONENT_LIB} PRIVATE PROBE_LEVEL=${PROBE_LEVEL})
