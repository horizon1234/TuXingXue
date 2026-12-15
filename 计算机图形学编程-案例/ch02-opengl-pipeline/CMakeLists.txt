cmake_minimum_required(VERSION 3.21)
project(Chapter02OpenGLPipeline LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 OpenGL)
qt_standard_project_setup()

qt_add_executable(ch02_pipeline WIN32
    src/main.cpp
    src/PipelineView.h
    src/PipelineView.cpp
)

qt_add_resources(ch02_pipeline pipeline_resources
    PREFIX "/"
    FILES
        qml/Main.qml
        shaders/point.vert
        shaders/triangle.vert
        shaders/solid.frag
        shaders/pattern.frag
)

target_link_libraries(ch02_pipeline PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::OpenGL)
if(MSVC)
    target_compile_options(ch02_pipeline PRIVATE /utf-8)
endif()
