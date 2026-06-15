cmake_minimum_required(VERSION 3.16)
project(SoraRBXESP CXX)

set(CMAKE_CXX_STANDARD 17)

# ImGui via FetchContent
include(FetchContent)
FetchContent_Declare(
    imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG v1.90.2
)
FetchContent_MakeAvailable(imgui)

# Source files
set(SOURCES
    src/main.cpp
    src/memory.cpp
    src/game.cpp
    src/overlay.cpp
)

add_executable(SoraRBXESP ${SOURCES})

target_include_directories(SoraRBXESP PRIVATE
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
    src
)

target_sources(SoraRBXESP PRIVATE
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_win32.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_dx11.cpp
)

target_link_libraries(SoraRBXESP PRIVATE
    d3d11
    dxgi
    d3dcompiler
    dwmapi
)

if(WIN32)
    target_link_libraries(SoraRBXESP PRIVATE
        user32
        kernel32
        psapi
    )
endif()
