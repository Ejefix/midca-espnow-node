cmake_minimum_required(VERSION 3.16)

# Integration firmware: an ESP-NOW node. ESP-NOW is the main function; the
# button, the status LED and the Ed25519 manufacturer check are auxiliary.
#
# The components live in the sibling projects and are reused in place:
#   ed25519  - manufacturer signature verification
#   espnow   - ESP-NOW link + manager
#   led      - WS2812 status indicator
#   button   - BOOT button

set(EXTRA_COMPONENT_DIRS
    "D:/MIDCA_IDF/Ed25519/components"
    "D:/MIDCA_IDF/ESP_NOW/components"
    "D:/MIDCA_IDF/LED/components"
    "D:/MIDCA_IDF/BUTTON/components"
)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(midca_espnow_node)
