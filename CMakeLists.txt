# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
cmake_minimum_required(VERSION 3.13)

set(PICO_BOARD pico_w)
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)

# Sets the needed CMAKE variables from env file
set(ENV_FILE "${CMAKE_CURRENT_SOURCE_DIR}/.env")

# checks if the env file even exists
if(NOT EXISTS "${ENV_FILE}")
    set(WIFI_SSID "DEFAULT_SSID")
    set(WIFI_PASSWORD "DEFAULT_PASSWORD")
    set(SERVER_NAME "spg3.nfejes.me")
    set(SERVER_IP "4.233.89.145")
    set(SERVER_PORT 8800)
    set(SERVER_DESKS_URI "/api/desks/")
else()

set_property(DIRECTORY APPEND PROPERTY
    CMAKE_CONFIGURE_DEPENDS "${ENV_FILE}"
)

# reads the env file
file(STRINGS "${ENV_FILE}" ENV_VARIABLES)

foreach(ENV_VARIABLE IN LISTS ENV_VARIABLES)
    if(ENV_VARIABLE MATCHES "^([A-Za-z_][A-Za-z0-9_]*)=(.*)$")
        set(${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    endif()
endforeach()
endif()

foreach(REQUIRED_VAR IN ITEMS
    WIFI_SSID
    WIFI_PASSWORD
    SERVER_NAME
    SERVER_IP
    SERVER_PORT
    SERVER_DESKS_URI
)
    if(NOT DEFINED ${REQUIRED_VAR} OR "${${REQUIRED_VAR}}" STREQUAL "")
        message(FATAL_ERROR "Missing configuration: ${REQUIRED_VAR}")
    endif()
endforeach()

include(pico_sdk_import.cmake)

if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()

set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)

set(picoVscode "${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake")

if(EXISTS "${picoVscode}")
    include("${picoVscode}")
endif()

project(desk_pico C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
pico_sdk_init()

# TODO - Make sure the file is properly defined and configured with what's needed
add_executable(desk_pico src/main.cpp src/desk-height.cpp src/wifi-connector.cpp  src/api-service.cpp  src/desk-service.cpp)

target_link_libraries(desk_pico
        PRIVATE 
        pico_stdlib
        hardware_adc
        pico_cyw43_arch_lwip_threadsafe_background 
        hardware_adc
        pico_lwip_http
        pico_multicore
        pico_status_led
)

target_include_directories(desk_pico PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(desk_pico PRIVATE
    WIFI_SSID="${WIFI_SSID}"
    WIFI_PASSWORD="${WIFI_PASSWORD}" 
    SERVER_NAME="${SERVER_NAME}"
    SERVER_IP="${SERVER_IP}"
    SERVER_PORT=${SERVER_PORT}
    SERVER_DESKS_URI="${SERVER_DESKS_URI}"
)

pico_enable_stdio_usb(desk_pico 1)
pico_enable_stdio_uart(desk_pico 0)

pico_add_extra_outputs(desk_pico)