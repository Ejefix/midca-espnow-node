cmake_minimum_required(VERSION 3.16)

# Integration firmware: an ESP-NOW node. ESP-NOW is the main function; the
# button, the status LED and the Ed25519 manufacturer check are auxiliary.
#
# The components are NOT referenced by local paths: the IDF component manager
# pulls them from GitHub according to main/idf_component.yml:
#   ed25519  - manufacturer signature verification
#   espnow   - ESP-NOW link + manager
#   led      - WS2812 status indicator
#   button   - BOOT button

# Two per-deployment inputs are never stored in git, so the ed25519 component
# must be told where they are. Both live in certs/ next to this file:
#   mfr_pk.pem           - manufacturer PUBLIC key
#   device_signature.h   - this board's signature (made by tools/sign_*)
set(ED25519_PUBKEY_PEM "${CMAKE_CURRENT_LIST_DIR}/certs/mfr_pk.pem"
    CACHE FILEPATH "Manufacturer public key used by the ed25519 component")

set(ED25519_DEVICE_SIGNATURE_DIR "${CMAKE_CURRENT_LIST_DIR}/certs"
    CACHE PATH "Directory holding device_signature.h for the ed25519 component")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(midca_espnow_node)
