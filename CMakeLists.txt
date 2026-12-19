# --- Qt 6 GUI ---
find_package(Qt6 REQUIRED COMPONENTS Widgets Gui)
add_executable(tracker_gui WIN32
    gui/main.cpp
    gui/editor_ui.hpp
    gui/editor_ui.cpp
    gui/ipc_client.hpp
    gui/ipc_client.cpp
)
target_include_directories(tracker_gui PRIVATE gui)
target_link_libraries(tracker_gui PRIVATE Qt6::Widgets Qt6::Gui)
