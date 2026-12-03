cmake_minimum_required(VERSION 3.22)

#
# This file is generated only once,
# and is not re-generated if converter is called multiple times.
#
# User is free to modify the file as much as necessary
#

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)


# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# Set the project name
set(CMAKE_PROJECT_NAME H562_LVGL)

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM CXX)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/stm32cubemx)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    # ------------------------------------------------------------------
    # 底层系统驱动 (时钟 / 延时 / 串口)
    # ------------------------------------------------------------------
    ${CMAKE_SOURCE_DIR}/Drivers/SYSTEM/sys/sys.c
    ${CMAKE_SOURCE_DIR}/Drivers/SYSTEM/delay/delay.c
    ${CMAKE_SOURCE_DIR}/Drivers/SYSTEM/usart/usart.c

    # ------------------------------------------------------------------
    # 板级驱动 (LCD / 触摸 / LED / 按键 / 定时器)
    # 注意: lcd_ex.c 由 lcd.c 直接 #include, 不要单独编译
    # ------------------------------------------------------------------
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/LED/led.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/KEY/key.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/LCD/lcd.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/TOUCH/touch.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/TOUCH/gt9xxx.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/TOUCH/ft5206.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/TOUCH/ctiic.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/TIMER/btim.c

    # EEPROM (used by touch calibration data storage)
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/IIC/myiic.c
    ${CMAKE_SOURCE_DIR}/Drivers/BSP/24CXX/24cxx.c

    # ------------------------------------------------------------------
    # LVGL porting layer (display + touch input)
    # ------------------------------------------------------------------
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI/lvgl/examples/porting/lv_port_disp_template.c
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI/lvgl/examples/porting/lv_port_indev_template.c
)

# LVGL core library
file(GLOB_RECURSE LVGL_SRC ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI/lvgl/src/*.c)

# LVGL official demos (widgets / benchmark / stress / keypad_encoder / music)
file(GLOB_RECURSE LVGL_DEMO_SRC ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/*.c)

# ------------------------------------------------------------------
# 用户界面代码 (EEZ Studio / SquareLine Studio 导出)
# - 支持 C 和 C++(EEZ 使用 Flow 时会生成 .cpp)
# - 默认从工程根的 ui/ 和 src/ 递归收集
# - 导出前目录不存在/为空时, GLOB 结果为空, 不影响构建
# ------------------------------------------------------------------
file(GLOB_RECURSE USER_UI_SRC
    ${CMAKE_SOURCE_DIR}/ui/*.c
    ${CMAKE_SOURCE_DIR}/ui/*.cpp
    ${CMAKE_SOURCE_DIR}/src/*.c
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)

target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${LVGL_SRC}
    ${LVGL_DEMO_SRC}
    ${USER_UI_SRC}
)

# EEZ 生成的代码里使用了 _() 文本包装宏, 用强制包含的方式注入(只作用于 ui/ 下的源文件)
set_source_files_properties(${USER_UI_SRC} PROPERTIES
    COMPILE_OPTIONS "-include;${CMAKE_SOURCE_DIR}/ui/eez_compat.h"
)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # 驱动与中间件根目录
    ${CMAKE_SOURCE_DIR}/Drivers
    ${CMAKE_SOURCE_DIR}/Middlewares

    # LVGL core (lvgl.h / lv_conf.h)
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI/lvgl

    # 供移植层解析 "lvgl/lvgl.h"
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI

    # LVGL 移植层
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI/lvgl/examples/porting

    # LVGL 官方示例
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/widgets
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/benchmark
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/stress
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/keypad_encoder
    ${CMAKE_SOURCE_DIR}/Middlewares/LVGL/GUI_APP/demos/music

    # 用户界面代码 (EEZ / SquareLine 导出)
    ${CMAKE_SOURCE_DIR}/ui
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/src/ui
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Tell LVGL to look for lv_conf.h among the include paths (lvgl folder)
    LV_CONF_INCLUDE_SIMPLE
)

# Remove wrong libob.a library dependency when using cpp files
list(REMOVE_ITEM CMAKE_C_IMPLICIT_LINK_LIBRARIES ob)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx

    # Add user defined libraries
)
