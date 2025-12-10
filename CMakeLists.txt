cmake_minimum_required(VERSION 3.10)

# 设置输出目录
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

# 项目名称
project(zhou C ASM)

# 输出 compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 添加启动文件
set(STARTUP_FILE ${CMAKE_CURRENT_SOURCE_DIR}/core/startup_stm32f401xe.s)
set(OS_CPU_A_FILE ${CMAKE_CURRENT_SOURCE_DIR}/OS/os_cpu_a.s)
set(SEGGER_RTT_ASM_FILE ${CMAKE_CURRENT_SOURCE_DIR}/SEGGER/Sys_View_Src/SEGGER_RTT_ASM_ARMv7M.S)

# 添加链接器脚本文件
set(LINKER_SCRIPT ${CMAKE_CURRENT_SOURCE_DIR}/Script/STM32F401RETx_FLASH.ld)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/core)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/STM32_stdlib/library)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/STM32_stdlib/Startup)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/OS)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/SEGGER/Sys_View_Config)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/SEGGER/Sys_View_Src)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user/hardware)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user/software)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user/system)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user/camera)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/user/User)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/Script)


# 添加源文件
file(GLOB SOURCE_FILES 
    "${CMAKE_CURRENT_SOURCE_DIR}/user/hardware/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/user/software/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/user/system/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/user/User/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/OS/*.c" 
    "${CMAKE_CURRENT_SOURCE_DIR}/STM32_stdlib/library/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/SEGGER/Sys_View_Config/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/SEGGER/Sys_View_Src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/user/camera/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/Script/*.c")
    set(SOURCE_FILES ${SOURCE_FILES})
# AUX_SOURCE_DIRECTORY(${CMAKE_CURRENT_SOURCE_DIR}/STM32F40x_FWLib/src SOURCE_LIB)

# 设置编译器和链接器
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)
set(CMAKE_LINKER arm-none-eabi-ld)

# 增加宏定义 - 添加浮点支持相关宏
add_definitions(-DSTM32F401xx -DUSE_STDPERIPH_DRIVER -D__VFP_FP__ -D__FPU_PRESENT=1)

# 设置编译选项 - 添加浮点支持
set(CMAKE_C_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=hard -mfpu=fpv4-sp-d16 -std=c99 -g -Os \
    -ffunction-sections -fdata-sections -Wall -Wextra \
    -Wno-self-assign -Wno-unused-parameter -Wno-empty-body \
    -mthumb-interwork")

# 设置汇编选项 - 添加浮点支持
set(CMAKE_ASM_FLAGS "-mthumb -mcpu=cortex-m4 -mfloat-abi=hard -mfpu=fpv4-sp-d16 -g -x assembler-with-cpp")

# 设置链接选项 - 添加浮点支持
set(CMAKE_EXE_LINKER_FLAGS "-mthumb -mabi=aapcs -mcpu=cortex-m4 -mfloat-abi=hard -mfpu=fpv4-sp-d16 \
    --specs=nano.specs --specs=nosys.specs -u _printf_float -u _scanf_float \
    -Wl,--gc-sections -Wl,--allow-multiple-definition -Wl,-Map=${PROJECT_NAME}.map -T${LINKER_SCRIPT}")
# 添加可执行文件
add_executable(${PROJECT_NAME}.elf ${SOURCE_FILES} ${STARTUP_FILE} ${OS_CPU_A_FILE} ${SEGGER_RTT_ASM_FILE})
target_link_libraries(${PROJECT_NAME}.elf -Wl,-Map=${PROJECT_NAME}.map -Wl,--gc-sections -Wl,--print-memory-usage -Wl,-lc -lm)

# 添加目标文件
add_custom_target(${PROJECT_NAME}.bin ALL DEPENDS ${PROJECT_NAME}.elf COMMAND arm-none-eabi-objcopy -Obinary ${PROJECT_NAME}.elf ${PROJECT_NAME}.bin)
# 烧录程序
add_custom_target(flash COMMAND st-flash --reset write ${PROJECT_NAME}.bin 0x08000000 WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})
add_custom_target(stlink_flash 
    COMMAND sudo openocd 
        -f interface/stlink.cfg 
        -f target/stm32f4x.cfg 
        -c "init" 
        -c "reset halt" 
        -c "flash write_image erase ${PROJECT_NAME}.bin 0x08000000" 
        -c "reset halt" 
        -c "shutdown"
        -c "exit"
    WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}
    DEPENDS ${PROJECT_NAME}.bin
    COMMENT "Flashing with ST-Link using OpenOCD"
)
# # ST-Link/DAPLink 烧录
# add_custom_target(openocd COMMAND openocd -f interface/stlink-v2.cfg -f target/stm32f4x.cfg -c init -c "reset halt" -c "flash write_image erase ${PROJECT_NAME}.bin 0x08000000" -c "reset" -c shutdown WORKING_DIRECTORY ${CMAKE_RUNTIME_OUTPUT_DIRECTORY})