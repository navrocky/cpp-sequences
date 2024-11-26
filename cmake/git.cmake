if(EXISTS ${CMAKE_SOURCE_DIR}/.git)
    find_package(Git)
endif()

function(git_write_changelog CHANGELOG_FILE_NAME)

    find_program(XXD_EXECUTABLE "xxd")
    if((NOT XXD_EXECUTABLE) OR (NOT GIT_FOUND))
        file(WRITE "${CHANGELOG_FILE_NAME}" "no changelog")
        return()
    endif()

    execute_process(
        COMMAND ${GIT_EXECUTABLE} log --oneline --decorate
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_FILE "${CMAKE_CURRENT_BINARY_DIR}/${CHANGELOG_FILE_NAME}"
        OUTPUT_STRIP_TRAILING_WHITESPACE)

    execute_process(
        COMMAND ${XXD_EXECUTABLE} -i "${CHANGELOG_FILE_NAME}"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        OUTPUT_FILE "${CHANGELOG_FILE_NAME}.h")

endfunction()

macro(get_git_info REVISION_VAR_NAME COMMIT_NUMBER_VAR_NAME REV_VERSION_VAR_NAME VERSION_VAR_NAME)
    set(${REVISION_VAR_NAME} "0")
    set(${COMMIT_NUMBER_VAR_NAME} "0")
    set(${REV_VERSION_VAR_NAME} "0")
    set(${VERSION_VAR_NAME} "0")
    if(GIT_FOUND)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE ${REVISION_VAR_NAME}
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} rev-list --count HEAD
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE ${COMMIT_NUMBER_VAR_NAME}
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --tags
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE ${REV_VERSION_VAR_NAME}
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        execute_process(
            COMMAND ${GIT_EXECUTABLE} describe --abbrev=0
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            OUTPUT_VARIABLE ${VERSION_VAR_NAME}
            ERROR_QUIET
            OUTPUT_STRIP_TRAILING_WHITESPACE)
        message(STATUS "Git revision: ${${REVISION_VAR_NAME}}" )
        message(STATUS "Git commit number: ${${COMMIT_NUMBER_VAR_NAME}}" )
        message(STATUS "Git rev version: ${${REV_VERSION_VAR_NAME}}" )
        message(STATUS "Version: ${${VERSION_VAR_NAME}}" )
    endif()
endmacro()
