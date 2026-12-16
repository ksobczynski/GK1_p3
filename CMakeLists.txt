cmake_minimum_required(VERSION 3.16)

project(p3 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(p3
    src/main.cpp
    src/model/BezierCurve.cpp
    src/ui/CanvasWidget.cpp
    src/ui/MainWindow.cpp
    src/render/Rotation.cpp
    src/render/Gradient.cpp
)

target_link_libraries(p3 PRIVATE Qt6::Widgets)

target_compile_options(p3 PRIVATE $<$<CONFIG:Release>:-ffast-math -fno-finite-math-only>)

target_include_directories(p3 PRIVATE src)
