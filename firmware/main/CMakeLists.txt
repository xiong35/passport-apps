idf_component_register(
    SRCS "chat_main.c" "chat_core.c" "chat_store.c" "chat_net.c"
         "chat_ark.c" "chat_response.c" "chat_ui.c" "../assets/images/cubee/cubee_assets.c" "../assets/fonts/passport_cjk_16.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_event esp_netif esp_timer esp_wifi nvs_flash esp_http_client
             esp_http_server esp_partition mbedtls json
)
