# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.2.0)
set(toolchainVersion 14_2_Rel1)
set(picotoolVersion 2.2.0-a4)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico_w CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(bitdoglab C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(bitdoglab 
    bitdoglab.c
    st7920_spi.c
    telaInicial.c
    pcf8575.c
    pcf8574.c
    encoder.c
    joystick.c
    serial.c
    ssd1306.c
    vl53l0x.c
    pca9685.c
    mpu6050.c
)

pico_set_program_name(bitdoglab "bitdoglab")
pico_set_program_version(bitdoglab "0.1")

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(bitdoglab 1)
pico_enable_stdio_usb(bitdoglab 1)

# As credenciais ficam apenas no cabeçalho local.
if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/wifi_local.h")
    message(FATAL_ERROR "Copie wifi_local.exemplo.h para wifi_local.h e configure a rede local.")
endif()

# Add the standard library to the build
target_link_libraries(bitdoglab
        pico_stdlib
        hardware_pwm
        hardware_clocks
        pico_stdlib
        pico_cyw43_arch_lwip_threadsafe_background  # Para Wi-Fi (CYW43 + lwIP)
        hardware_uart
        hardware_adc
        hardware_flash 
        hardware_gpio 
        hardware_spi 
        hardware_i2c 
        hardware_pwm
        FreeRTOS-Kernel
        FreeRTOS-Kernel-Heap4)

# Add the standard include files to the build
target_include_directories(bitdoglab PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)
set(FREERTOS_KERNEL_PATH ${CMAKE_CURRENT_LIST_DIR}/FreeRTOS-Kernel)
include(${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040/FreeRTOS_Kernel_import.cmake)

# Add any user requested libraries
target_link_libraries(bitdoglab 
        
        )

pico_add_extra_outputs(bitdoglab)

