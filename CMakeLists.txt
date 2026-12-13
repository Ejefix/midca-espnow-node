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
#
# The keys are never in git. The ed25519 component ships its own certs/ folder
# (with a README saying what goes there) and reads the keys from it, so there is
# no path to configure here:
#
#   managed_components/ed25519/certs/mfr_pk.pem
#   managed_components/ed25519/certs/device_signature.h
#
# If either is missing the build stops and names the exact path.

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(midca_espnow_node)
