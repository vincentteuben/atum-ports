cmake_minimum_required(VERSION 3.22)
project(atum_android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
get_filename_component(PORT "${CMAKE_CURRENT_SOURCE_DIR}/../../../.." ABSOLUTE)
set(VENDOR "${PORT}/vendor")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
get_filename_component(LLVM_BIN "${CMAKE_C_COMPILER}" DIRECTORY)

if(ANDROID_ABI STREQUAL "arm64-v8a")
    set(KERNEL_TARGET aarch64-linux-android24)
    set(MACHINE 2)
    set(ARCH_FLAGS -mbranch-protection=none)
elseif(ANDROID_ABI STREQUAL "x86_64")
    set(KERNEL_TARGET x86_64-linux-android24)
    set(MACHINE 1)
    set(ARCH_FLAGS -fcf-protection=none)
else()
    message(FATAL_ERROR "Unsupported native ABI")
endif()

function(kernel name source version)
    set(obj "${CMAKE_CURRENT_BINARY_DIR}/${name}.o")
    set(header "${CMAKE_CURRENT_BINARY_DIR}/${name}.h")
    add_custom_command(OUTPUT "${header}"
        COMMAND "${CMAKE_C_COMPILER}" --target=${KERNEL_TARGET}
            -c -Os -ffreestanding -fPIC -fno-stack-protector
            -fno-asynchronous-unwind-tables -fno-unwind-tables ${ARCH_FLAGS}
            "${VENDOR}/kernel/${source}" -o "${obj}"
        COMMAND "${Python3_EXECUTABLE}" "${PORT}/tools/pack_kernel.py"
            "${obj}" "${header}" "${LLVM_BIN}/llvm-objcopy"
            "${LLVM_BIN}/llvm-readelf" "${LLVM_BIN}/llvm-nm"
            ${MACHINE} ${version} ${name}
        DEPENDS "${VENDOR}/kernel/${source}" "${PORT}/tools/pack_kernel.py"
        VERBATIM)
    set(KERNEL_HEADERS ${KERNEL_HEADERS} "${header}" PARENT_SCOPE)
endfunction()

kernel(hello_image hello.c 1)
kernel(context_image context.c 2)
add_library(atum SHARED native.cpp acceptance.cpp
    "${VENDOR}/src/spark.c" "${VENDOR}/src/transfer.c"
    "${VENDOR}/src/target/posix/bootloader.cpp" ${KERNEL_HEADERS})
target_include_directories(atum PRIVATE "${VENDOR}/include" "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_definitions(atum PRIVATE ATUM_BURNER_NULL)
target_compile_options(atum PRIVATE -Wall -Wextra)
target_link_libraries(atum PRIVATE log)
