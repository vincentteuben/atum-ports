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

# The original Spectacle compositor and the independent flat RAITH kernel.
include(FetchContent)
macro(spectacle_dep name repository revision)
    FetchContent_Declare(${name} GIT_REPOSITORY https://github.com/${repository}.git
        GIT_TAG ${revision} SOURCE_SUBDIR no-cmake)
    FetchContent_MakeAvailable(${name})
endmacro()
spectacle_dep(demo vincentteuben/Demo 2329042120dbb1aae5d98a72f73c30f2451c6cad)
spectacle_dep(raith vincentteuben/raith 9897424ded107034befc08753e9419e2845d12ac)
spectacle_dep(rasta vincentteuben/rasta c614e76c3ce530ec45152298b553bc685d46770a)
spectacle_dep(kehmra vincentteuben/kehmra 1930c98814d23299bdccf5d8e73a69babee9b294)
set(tinyxml2_BUILD_TESTING OFF CACHE BOOL "" FORCE)
FetchContent_Declare(tinyxml2 GIT_REPOSITORY https://github.com/leethomason/tinyxml2.git GIT_TAG 10.0.0)
FetchContent_MakeAvailable(tinyxml2)
add_library(spectacle_art STATIC
    "${demo_SOURCE_DIR}/src/spectacle.cpp" "${demo_SOURCE_DIR}/web/show.cpp"
    "${rasta_SOURCE_DIR}/src/rasta.cpp" "${kehmra_SOURCE_DIR}/src/kehmra.cpp")
set_target_properties(spectacle_art PROPERTIES CXX_STANDARD 17 POSITION_INDEPENDENT_CODE ON)
target_include_directories(spectacle_art PUBLIC "${demo_SOURCE_DIR}/src" "${demo_SOURCE_DIR}/web"
    PRIVATE "${rasta_SOURCE_DIR}/include" "${kehmra_SOURCE_DIR}/include")
target_compile_definitions(spectacle_art PRIVATE DEMO_WEB Display=RastaDisplay
    KEHMRA_AA_GRID=3 SPECTACLE_POSITION_CACHE)
target_compile_options(spectacle_art PRIVATE -O3 -ffp-contract=off)
target_link_libraries(spectacle_art PRIVATE tinyxml2::tinyxml2)

set(RAITH_OBJ "${CMAKE_CURRENT_BINARY_DIR}/raith_image.o")
set(RAITH_HEADER "${CMAKE_CURRENT_BINARY_DIR}/raith_image.h")
add_custom_command(OUTPUT "${RAITH_HEADER}"
    COMMAND "${CMAKE_CXX_COMPILER}" --target=${KERNEL_TARGET}
        -std=c++11 -c -O2 -ffreestanding -fPIC -fno-exceptions -fno-rtti
        -fno-stack-protector -fno-asynchronous-unwind-tables -fno-unwind-tables
        -fno-builtin -fno-vectorize -fno-slp-vectorize ${ARCH_FLAGS}
        "-I${raith_SOURCE_DIR}/include" "${raith_SOURCE_DIR}/kernel/flat.cpp" -o "${RAITH_OBJ}"
    COMMAND "${Python3_EXECUTABLE}" "${PORT}/tools/pack_kernel.py"
        "${RAITH_OBJ}" "${RAITH_HEADER}" "${LLVM_BIN}/llvm-objcopy"
        "${LLVM_BIN}/llvm-readelf" "${LLVM_BIN}/llvm-nm" ${MACHINE} 2 raith_image .text.kernel
    DEPENDS "${raith_SOURCE_DIR}/kernel/flat.cpp" "${raith_SOURCE_DIR}/include/raith_kernel.h"
        "${raith_SOURCE_DIR}/include/raith_pixels.h" "${PORT}/tools/pack_kernel.py"
    VERBATIM)
target_sources(atum PRIVATE spectacle_android.cpp "${RAITH_HEADER}")
target_include_directories(atum PRIVATE "${raith_SOURCE_DIR}/include")
target_link_libraries(atum PRIVATE spectacle_art android)
set_target_properties(atum PROPERTIES CXX_STANDARD 17)
