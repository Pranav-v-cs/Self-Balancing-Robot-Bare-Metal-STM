cmake_minimum_required(VERSION 3.15)

# 1. FORCE BARE-METAL COMPILER TARGETS
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# BYPASS THE CMAKE COMPILER TEST (CRITICAL FIX FOR BARE-METAL)
set(CMAKE_TRY_COMPILE_TARGET_TYPE "STATIC_LIBRARY")

set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_OBJCOPY arm-none-eabi-objcopy)

# 2. Now initialize your project mapping
project(blue_pill_blink C ASM)

# 3. Apply your custom bare-metal compiler flags
set(COMMON_FLAGS "-mcpu=cortex-m3 -mthumb -ffreestanding -nostdlib")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} ${COMMON_FLAGS} -O2")
set(CMAKE_ASM_FLAGS "${CMAKE_ASM_FLAGS} ${COMMON_FLAGS}")

# 4. Link everything using your custom link.ld script
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -T ${CMAKE_CURRENT_SOURCE_DIR}/link.ld -Wl,--gc-sections")

# 5. Create the primary executable target (.elf)
add_executable(firmware.elf main.c)

# 6. Automatically extract the raw .bin file after compiling
add_custom_command(TARGET firmware.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary firmware.elf firmware.bin
    COMMENT "Extracting raw binary payload to firmware.bin..."
)
