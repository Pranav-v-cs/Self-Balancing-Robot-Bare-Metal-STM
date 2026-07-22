cmake_minimum_required(VERSION 3.20)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR cortex-m3)

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
project(SelfBalancingRobot C)

# ==========================================================
# Compiler Settings
# ==========================================================

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# ==========================================================
# CPU Options
# ==========================================================

set(MCU_FLAGS
    -mcpu=cortex-m3
    -mthumb
)

# ==========================================================
# Compiler Flags
# ==========================================================

add_compile_options(
    ${MCU_FLAGS}
    -Wall
    -Wextra
    -Wpedantic
    -O0
    -ffreestanding
    -ffunction-sections
    -fdata-sections
)

# ==========================================================
# Linker Flags
# ==========================================================

add_link_options(
    ${MCU_FLAGS}
    -T${CMAKE_SOURCE_DIR}/linker.ld
    -nostartfiles
    -specs=nosys.specs
    -Wl,--gc-sections
)

# ==========================================================
# Include Directories
# ==========================================================

include_directories(
    ${CMAKE_SOURCE_DIR}/include
)

# ==========================================================
# Source Files
# ==========================================================

set(SOURCES

    src/startup.c
    src/main.c

    src/systick.c
    src/gpio.c
    src/i2c.c
    src/usart.c
    src/pwm.c

    src/mpu6050.c

    src/kalman.c
    src/pid.c
)

# ==========================================================
# Executable
# ==========================================================

add_executable(${PROJECT_NAME}.elf
    ${SOURCES}
)

target_link_libraries(${PROJECT_NAME}.elf
    m
)

# ==========================================================
# Generate HEX and BIN
# ==========================================================

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD

    COMMAND arm-none-eabi-objcopy
            -O ihex
            $<TARGET_FILE:${PROJECT_NAME}.elf>
            ${PROJECT_NAME}.hex

    COMMAND arm-none-eabi-objcopy
            -O binary
            $<TARGET_FILE:${PROJECT_NAME}.elf>
            ${PROJECT_NAME}.bin
)
