# Pre build script for bsign-ing binary

set(CMAKE_MODULE_PATH ${CMAKE_CURRENT_LIST_DIR})

find_package(BSign REQUIRED)

# set(CMAKE_EXECUTE_PROCESS_COMMAND_ECHO STDOUT)

if(NOT BSIGN_KEY_ID)
  message(FATAL_ERROR "BSIGN_KEY_ID not provided. Use: cpack -D BSIGN_KEY_ID=xxx")
endif()

if(NOT BSIGN_KEY_PASSWORD)
  message(FATAL_ERROR "BSIGN_KEY_PASSWORD not provided. Use: cpack -D BSIGN_KEY_PASSWORD=xxx")
endif()

set(KEY_PASSWORD_FILE "${CPACK_TEMPORARY_DIRECTORY}/privkey_password.txt")
write_file("${KEY_PASSWORD_FILE}" "${BSIGN_KEY_PASSWORD}")

bsign("${CPACK_TEMPORARY_INSTALL_DIRECTORY}/usr/bin/signer" "${BSIGN_KEY_ID}" "${KEY_PASSWORD_FILE}")

file(REMOVE "${KEY_PASSWORD_FILE}")
