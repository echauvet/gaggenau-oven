# Espressif's SIMD drawing routines (ESP32-S3) for LVGL.
# Assembly sources taken unmodified from esp_lvgl_port 2.9.2
# (https://github.com/espressif/esp-bsp, Apache-2.0, see LICENSE-esp_lvgl_port.txt).
# lv_simd_mask*.{S,c}: masked color fill, written for this project (MIT).
# lv_macro_memcpy.S is not compiled on its own: it is #included by
# lv_rgb565_blend_normal_to_rgb565_esp32s3.S.
idf_component_register(
    SRCS
        "src/lv_color_blend_to_rgb565_esp32s3.S"
        "src/lv_rgb565_blend_normal_to_rgb565_esp32s3.S"
        "src/lv_simd_mask_mix_esp32s3.S"
        "src/lv_simd_mask.c"
    INCLUDE_DIRS "include"
    REQUIRES lvgl__lvgl
)

# LVGL includes lv_blend_esp32s3.h (LV_DRAW_SW_ASM_CUSTOM_INCLUDE): give it the path.
idf_component_get_property(lvgl_lib lvgl__lvgl COMPONENT_LIB)
target_include_directories(${lvgl_lib} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/include")

# Force the assembly routines (referenced from LVGL) into the link.
target_link_libraries(${lvgl_lib} INTERFACE ${COMPONENT_LIB})
set_property(TARGET ${COMPONENT_LIB} APPEND PROPERTY INTERFACE_LINK_LIBRARIES "-u lv_color_blend_to_rgb565_esp")
set_property(TARGET ${COMPONENT_LIB} APPEND PROPERTY INTERFACE_LINK_LIBRARIES "-u lv_rgb565_blend_normal_to_rgb565_esp")
