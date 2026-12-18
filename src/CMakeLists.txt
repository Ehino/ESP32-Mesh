if(LAB_HARDWARE_TEST)
    idf_component_register(SRCS "../examples/hardware_test/main.cpp" "Hardware.cpp"
                           INCLUDE_DIRS "../include"
                           REQUIRES esp_driver_gpio esp_adc esp_timer)
else()
    idf_component_register(SRCS "main.cpp" "Hardware.cpp" "MeshNetwork.cpp" "Sound.cpp" "Phone.cpp"
                           INCLUDE_DIRS "../include"
                           REQUIRES esp_driver_gpio esp_driver_uart esp_driver_ledc esp_driver_gptimer
                                    esp_adc esp_http_server esp_wifi esp_event esp_netif esp_timer nvs_flash json)
    target_add_binary_data(${COMPONENT_LIB} "phone.html" BINARY)
    target_add_binary_data(${COMPONENT_LIB} "../audio/da.pcm" BINARY)
    target_add_binary_data(${COMPONENT_LIB} "../audio/doubleu.pcm" BINARY)
endif()
