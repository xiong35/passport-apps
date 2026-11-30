idf_component_register(
    SRCS "passport_main.c" "reef_app.c" "reef_core.c" "reef_assets.c"
         "chat_main.c" "chat_core.c" "chat_store.c" "passport_net.c" "passport_settings.c"
         "chat_ark.c" "chat_response.c" "chat_ui.c" "../assets/images/cubee/cubee_assets.c"
         "../assets/fonts/passport_cjk_16.c" "../assets/fonts/passport_cjk_12.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_event esp_netif esp_timer esp_wifi nvs_flash esp_http_client
             esp_http_server esp_partition mbedtls json
)

target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/../assets/images/reef/reef_images.bin" BINARY)
