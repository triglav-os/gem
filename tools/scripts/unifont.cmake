# Downloads the pinned GNU Unifont .hex.gz into build/deps/downloads once,
# verifies its SHA-256 and decompresses it for resgen.
#
# SPDX-License-Identifier: GPL-2.0-or-later
# Copyright (C) 2026 tomaz stih

foreach(variable URL ARCHIVE SHA256 OUTPUT)
    if(NOT DEFINED ${variable})
        message(FATAL_ERROR "unifont.cmake: ${variable} is required")
    endif()
endforeach()

if(EXISTS "${ARCHIVE}")
    file(SHA256 "${ARCHIVE}" actual)
    if(NOT actual STREQUAL SHA256)
        file(REMOVE "${ARCHIVE}")
    endif()
endif()
if(NOT EXISTS "${ARCHIVE}")
    file(DOWNLOAD "${URL}" "${ARCHIVE}.part"
        EXPECTED_HASH SHA256=${SHA256}
        TLS_VERIFY ON
        STATUS status)
    list(GET status 0 code)
    if(NOT code EQUAL 0)
        file(REMOVE "${ARCHIVE}.part")
        message(FATAL_ERROR "Cannot download GNU Unifont: ${status}. "
            "Configure with -DGEM_UNIFONT=OFF to build without the fallback.")
    endif()
    file(RENAME "${ARCHIVE}.part" "${ARCHIVE}")
endif()

find_program(GZIP_EXECUTABLE gzip REQUIRED)
get_filename_component(directory "${OUTPUT}" DIRECTORY)
file(MAKE_DIRECTORY "${directory}")
execute_process(COMMAND "${GZIP_EXECUTABLE}" -dc "${ARCHIVE}"
    OUTPUT_FILE "${OUTPUT}.part"
    RESULT_VARIABLE result)
if(NOT result EQUAL 0)
    file(REMOVE "${OUTPUT}.part")
    message(FATAL_ERROR "Cannot decompress ${ARCHIVE}")
endif()
file(RENAME "${OUTPUT}.part" "${OUTPUT}")
