idf_component_register(
    SRCS "src/espnow_node_api.cpp" "src/app_result.cpp" "src/node_state_blink.cpp" "src/node_error_blink.cpp" "src/node_state_result.cpp"
    INCLUDE_DIRS "include"
    REQUIRES
        led
        button
        espnow
        ed25519
    PRIV_REQUIRES
        esp_hw_support
        freertos
)

# Optional local auto-signing. tools/generate_device_signature.ps1 is not in the
# repository (it is git-ignored); if it is present, sign the connected board
# before the ed25519 component is compiled. With no board, or with several, the
# script only warns and keeps the existing signature.
set(_autosign "${CMAKE_CURRENT_LIST_DIR}/../../tools/generate_device_signature.ps1")

if(EXISTS "${_autosign}")
    add_custom_target(generate_device_signature
        COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File "${_autosign}"
        VERBATIM
    )

    idf_component_get_property(_ed25519_lib ed25519 COMPONENT_LIB)
    add_dependencies(${_ed25519_lib} generate_device_signature)
endif()
