# LVGL PC 预览器 (独立工程, 不影响固件构建)
#
# 复用:
#   ../Middlewares/LVGL/GUI/lvgl    LVGL 8.2 源码 + 工程自己的 lv_conf.h
#   ../ui                           界面代码 (EEZ 导出 + 手写逻辑)
# 只替换最底层: 显示 -> Win32 GDI 窗口, 触摸 -> 鼠标
#
# 构建:
#   cmake -S sim -B sim/build -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build sim/build
# 运行:
#   sim/build/lvgl_sim.exe

cmake_minimum_required(VERSION 3.22)
project(lvgl_sim C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

get_filename_component(SIM_ROOT  "${CMAKE_CURRENT_SOURCE_DIR}" ABSOLUTE)
get_filename_component(PROJ_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

set(LVGL_DIR "${PROJ_ROOT}/Middlewares/LVGL/GUI/lvgl")
set(UI_DIR   "${PROJ_ROOT}/ui")

# ---- LVGL 内核 ----
file(GLOB_RECURSE LVGL_SRC "${LVGL_DIR}/src/*.c")

# ---- 界面代码 (与固件同一份) ----
file(GLOB UI_SRC "${UI_DIR}/*.c" "${UI_DIR}/*.cxx" "${UI_DIR}/*.cpp")
# 模拟器自己调用 ui_init()/ui_tick(), 不需要 ui_port 这层探测
list(REMOVE_ITEM UI_SRC "${UI_DIR}/ui_port.c")

add_executable(lvgl_sim
    "${SIM_ROOT}/sim_main.c"
    ${LVGL_SRC}
    ${UI_SRC}
)

target_include_directories(lvgl_sim PRIVATE
    "${PROJ_ROOT}/Middlewares/LVGL/GUI"     # <lvgl/lvgl.h>
    "${LVGL_DIR}"                           # lv_conf.h
    "${UI_DIR}"                             # ui.h / screens.h ...
)

# 与固件保持一致: 用 LV_CONF_INCLUDE_SIMPLE 找 lv_conf.h
target_compile_definitions(lvgl_sim PRIVATE LV_CONF_INCLUDE_SIMPLE)

# EEZ 生成代码需要的兼容补丁(_() 宏 / 8.3 的动画枚举名)
if (UI_SRC)
    set_source_files_properties(${UI_SRC} PROPERTIES
        COMPILE_OPTIONS "-include;${UI_DIR}/eez_compat.h")
endif()

if (WIN32)
    target_link_libraries(lvgl_sim PRIVATE gdi32 user32)
endif()

# 输出到 sim/build/ 下, 方便直接双击
set_target_properties(lvgl_sim PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)
