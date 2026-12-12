cmake_minimum_required(VERSION 3.16)
project(atum_flame512 C)
if(NOT NINTENDO_SWITCH2)
    message(FATAL_ERROR "Use the libounce Switch 2 toolchain, not Switch 1")
endif()
find_program(NODE_EXE node REQUIRED NO_CMAKE_FIND_ROOT_PATH)
find_program(PYTHON_EXE python3 REQUIRED NO_CMAKE_FIND_ROOT_PATH)
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/fixture.h"
    COMMAND "${NODE_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/vendor/tools/make_flame_fixture.mjs"
        "${CMAKE_CURRENT_BINARY_DIR}/flame.rgb565"
    COMMAND "${PYTHON_EXE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/embed.py"
        "${CMAKE_CURRENT_BINARY_DIR}/flame.rgb565" "${CMAKE_CURRENT_BINARY_DIR}/fixture.h"
    DEPENDS vendor/tools/make_flame_fixture.mjs tools/embed.py VERBATIM)
add_executable(atum-flame512 src/switch2_main.c src/flame512.c
    vendor/src/spark.c vendor/src/transfer.c "${CMAKE_CURRENT_BINARY_DIR}/fixture.h")
target_include_directories(atum-flame512 PRIVATE include vendor/include "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_options(atum-flame512 PRIVATE -Wall -Wextra)
target_link_libraries(atum-flame512 PRIVATE nx)
if(NOT NX_ELF2NRO_EXE)
    message(FATAL_ERROR "elf2nro required")
endif()
add_custom_command(TARGET atum-flame512 POST_BUILD
    COMMAND "${NX_ELF2NRO_EXE}" "$<TARGET_FILE:atum-flame512>"
        "${CMAKE_CURRENT_BINARY_DIR}/atum-flame512.nro" VERBATIM)
