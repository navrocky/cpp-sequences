# Find bsign binary and provide bsign() function

find_program(BSIGN_EXECUTABLE
  NAMES bsign
  DOC "BSIGN executable"
)

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(BSign REQUIRED_VARS BSIGN_EXECUTABLE)

function(bsign target_file key_id key_password_file)
  if(NOT EXISTS ${target_file})
    message(FATAL_ERROR "Target ${target} not found")
  endif()

  execute_process(COMMAND 
    ${BSIGN_EXECUTABLE} 
    -N -s "--pgoptions=--batch --pinentry-mode=loopback --passphrase-file=${key_password_file} --default-key ${key_id}" 
    ${target_file}
    RESULT_VARIABLE ret
  )

  if(NOT ret EQUAL 0)
    message(FATAL_ERROR "${BSIGN_EXECUTABLE} Failed to sign ${target_file}")
  endif()
endfunction()

