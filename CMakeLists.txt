# sdltt: the Atari TT (and, later, the Falcon) with SDL 3.
#
#   cmake -S . -B build -G Ninja && cmake --build build
#   build/sdltt --help
#
# The machine is esp32ste's core (../esp32ste/components/atari_st, platform
# independent) built with ST_TT: its TT code is there, behind that flag, so
# the boards' builds (and sdlste's) don't change. The 68030 with its MMU is
# esp32emu's Musashi (../esp32emu, M68K_68030), the runtime sdlemu's
# (../sdlemu): all four cloned side by side.
cmake_minimum_required(VERSION 3.20)
project(sdltt C)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "" FORCE)
endif()

set(ESP32STE_DIR "${CMAKE_CURRENT_LIST_DIR}/../esp32ste" CACHE PATH "esp32ste checkout: the ST core")
if(NOT EXISTS "${ESP32STE_DIR}/components/atari_st/include/st.h")
    message(FATAL_ERROR "No esp32ste at ${ESP32STE_DIR}: clone github.com/rlucencic/esp32ste beside sdltt")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../sdlemu" sdlemu)

file(GLOB ST_SOURCES CONFIGURE_DEPENDS "${ESP32STE_DIR}/components/atari_st/*.c")
add_executable(sdltt
    src/main.c
    src/settings.c
    src/tos_rom.c
    ${ST_SOURCES})
target_include_directories(sdltt PRIVATE
    src
    "${ESP32STE_DIR}/components/atari_st/include"
    "${ESP32STE_DIR}/components/atari_st")
sdlemu_add_cores(sdltt musashi diskspace scsi z8530 dsp56k am7990 usernet)
# The 68030 with its MMU (Musashi's M68K_68030, as sdlmac3's), the core's TT
# code (ST_TT); the program-space reads through their own callbacks
# (M68K_FETCH_CALLBACKS: the 68030's instruction cache, mem.c's memory
# timing); none of the 68000's bus-slot, prefetch or fault-address
# options, which model the ST's 68000 cycle by cycle
target_compile_definitions(sdltt PRIVATE M68K_68030 M68K_FETCH_CALLBACKS ST_TT)
target_link_libraries(sdltt PRIVATE sdlemu)
target_compile_options(sdltt PRIVATE -Wall -Wextra -Wno-unused-parameter -Wno-unused-result)

install(TARGETS sdltt)
