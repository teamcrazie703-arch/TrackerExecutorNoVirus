cmake_minimum_required(VERSION 3.20)
project(TrackerMethod CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

add_library(tracker_dll SHARED
    dll/dllmain.cpp
    dll/tval_build.cpp
    dll/gt_inject.cpp
    dll/ipc.cpp
    dll/unc_fs.cpp
    dll/unc_http.cpp
    dll/unc_cmds.cpp
    dll/whitelist.cpp
)
target_include_directories(tracker_dll PRIVATE dll)
target_link_libraries(tracker_dll PRIVATE winhttp ws2_32)
set_target_properties(tracker_dll PROPERTIES PREFIX "" OUTPUT_NAME "tracker")

set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/third_party/imgui")
add_executable(tracker_gui WIN32
    gui/main.cpp
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
    ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)
target_include_directories(tracker_gui PRIVATE gui ${IMGUI_DIR} ${IMGUI_DIR}/backends)
target_link_libraries(tracker_gui PRIVATE d3d11 dxgi)
