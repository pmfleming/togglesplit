cmake_minimum_required(VERSION 3.27)

project(togglesplit
    DESCRIPTION "togglesplit plugin for Hyprland"
    VERSION 0.1.0
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

file(GLOB_RECURSE SRC "src/*.cpp")

add_library(togglesplit SHARED ${SRC})

find_package(PkgConfig REQUIRED)
pkg_check_modules(deps REQUIRED IMPORTED_TARGET
    hyprland
    libdrm
    libinput
    libudev
    pangocairo
    pixman-1
    wayland-server
    xkbcommon
)

target_link_libraries(togglesplit PRIVATE rt PkgConfig::deps)

install(TARGETS togglesplit)
