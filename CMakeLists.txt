cmake_minimum_required(VERSION 3.20)
project(TrackerMethod CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MOC/AUTOMOC per Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

add_compile_definitions(WIN32_LEAN_AND_MEAN NOMINMAX _CRT_SECURE_NO_WARNINGS)

# --- DLL ---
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

# --- Qt 6 GUI ---
find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)

add_executable(tracker_gui WIN32
    gui/main.cpp
    gui/editor_ui.hpp
    gui/ipc_client.hpp
    gui/ipc_client.cpp
)
target_include_directories(tracker_gui PRIVATE gui)
target_link_libraries(tracker_gui PRIVATE Qt6::Widgets Qt6::Gui)

# Discord RPC (opzionale: linka solo se la libreria esiste)
set(DISCORD_RPC_DIR "${CMAKE_SOURCE_DIR}/third_party/discord_rpc")
if(EXISTS "${DISCORD_RPC_DIR}/include/discord_rpc.h")
    target_include_directories(tracker_gui PRIVATE "${DISCORD_RPC_DIR}/include")
    if(EXISTS "${DISCORD_RPC_DIR}/lib/discord_rpc.lib")
        target_link_libraries(tracker_gui PRIVATE "${DISCORD_RPC_DIR}/lib/discord_rpc.lib")
    endif()
endif()
