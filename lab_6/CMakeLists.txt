# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w)

set(PROGRAM_NAME main)

cmake_minimum_required(VERSION 3.12)
include(pico_sdk_import.cmake)
project(${PROGRAM_NAME} C CXX ASM)
set(PICO_CYW43_ARCH lwip_sys_freertos CACHE STRING "" FORCE)


pico_sdk_init()


add_subdirectory(lib/http_client)

include_directories(./lib/http_client)


add_executable(main main.cpp) # main function to run.

target_include_directories(main
    PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/.
)
set_target_properties(main
    PROPERTIES
    COMPILE_FLAGS "-fno-rtti -fno-exceptions -fno-threadsafe-statics -nostdlib"
)

target_link_libraries(
    main
    http_client
    pico_stdlib
    hardware_spi 
    hardware_pwm 
    hardware_adc
    pico_cyw43_arch_lwip_threadsafe_background
    pico_lwip_http
    pico_lwip_mbedtls
    pico_mbedtls
    pico_lwip_sntp
)

                        
# target_compile_options(main PRIVATE
#     $<$<COMPILE_LANGUAGE:CXX>:-fno-threadsafe-statics>
# )

set_property(TARGET main APPEND_STRING PROPERTY LINK_FLAGS 
    "-Wl,--print-memory-usage"
)
# enable usb output, disable uart output
pico_enable_stdio_usb(main 1)
pico_enable_stdio_uart(main 0)


pico_add_extra_outputs(main)
