# Routines de dessin SIMD (ESP32-S3) d'Espressif pour LVGL.
# Sources assembleur reprises sans modification de esp_lvgl_port 2.9.2
# (https://github.com/espressif/esp-bsp, Apache-2.0, voir LICENSE-esp_lvgl_port.txt).
idf_component_register(
    SRCS
        "src/lv_color_blend_to_rgb565_esp32s3.S"
        "src/lv_rgb565_blend_normal_to_rgb565_esp32s3.S"
    INCLUDE_DIRS "include"
    REQUIRES lvgl__lvgl
)

# LVGL inclut lv_blend_esp32s3.h (LV_DRAW_SW_ASM_CUSTOM_INCLUDE) : on lui donne le chemin.
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_include_directories(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/include")

# Force l'édition de liens des routines assembleur (référencées depuis LVGL).
target_link_libraries(${lvgl_lib} INTERFACE ${COMPONENT_LIB})
set_property(TARGET ${COMPONENT_LIB} APPEND PROPERTY INTERFACE_LINK_LIBRARIES "-u lv_color_blend_to_rgb565_esp")
set_property(TARGET ${COMPONENT_LIB} APPEND PROPERTY INTERFACE_LINK_LIBRARIES "-u lv_rgb565_blend_normal_to_rgb565_esp")
