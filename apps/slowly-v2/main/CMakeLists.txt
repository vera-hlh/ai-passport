idf_component_register(
    SRCS "main.c"
         "app_home.c"
         "power.c"
         "power_state.c"
         "pq_ui.c"
         "slowly_progress.c"
         "slowly_progress_store.c"
         "slowly_audio.c"
         "slowly_voice.c"
         "slowly_alarm.c"
         "slowly_settings.c"
         "wordbank_data.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_event esp_hw_support esp_partition esp_timer nvs_flash
)

# 生成的中文点阵字体（assets/fonts/，见 tools/gen_font.py）
target_sources(${COMPONENT_LIB} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_16.c"
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_20.c"
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_14.c"
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_word_32.c"
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_ipa_20.c"
    "${CMAKE_CURRENT_LIST_DIR}/../assets/fonts/pq_font_latin_16.c"
)

target_compile_definitions(${COMPONENT_LIB} PRIVATE
    SLOWLY_EDITION="${SLOWLY_EDITION}"
    SLOWLY_REVISION="${SLOWLY_REVISION}"
    SLOWLY_VERSION="${SLOWLY_VERSION}"
)

# 200 词的 ADPCM 资源包（tools/wordbank/build_audio_pack.py 生成）
target_add_binary_data(${COMPONENT_LIB}
    "${CMAKE_CURRENT_LIST_DIR}/audio/slowly_audio.pack" BINARY)

# 中文语音包放在 storage 分区（0x400000）。先复制到 build/ 目录再注册：
# flash_args 里的路径必须是 build 目录内的安全相对路径，merge-bin 与
# verify/archive 工具都按这个路径处理。
set(SLOWLY_ZH_SRC "${CMAKE_CURRENT_LIST_DIR}/audio/slowly_zh.pack")
set(SLOWLY_ZH_BIN "${CMAKE_BINARY_DIR}/slowly_zh.bin")
add_custom_command(
    OUTPUT "${SLOWLY_ZH_BIN}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${SLOWLY_ZH_SRC}" "${SLOWLY_ZH_BIN}"
    DEPENDS "${SLOWLY_ZH_SRC}"
    COMMENT "Copy Chinese voice pack into the build directory"
    VERBATIM)
add_custom_target(slowly_zh_pack ALL DEPENDS "${SLOWLY_ZH_BIN}")
add_dependencies(${COMPONENT_LIB} slowly_zh_pack)
esptool_py_flash_to_partition(flash storage "${SLOWLY_ZH_BIN}")


