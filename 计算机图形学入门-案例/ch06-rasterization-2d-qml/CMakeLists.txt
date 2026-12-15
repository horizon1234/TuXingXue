cmake_minimum_required(VERSION 3.21)
project(Chapter06Rasterization2D VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.5)
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

# 像素算法单独编译，测试无需启动 QML 或创建窗口。
add_library(rasterizer STATIC src/rasterizer.cpp src/rasterizer.h)
target_link_libraries(rasterizer PUBLIC Qt6::Gui)
target_include_directories(rasterizer PUBLIC src)

qt_add_executable(ch06_rasterization
    src/main.cpp
    src/rastercontroller.cpp src/rastercontroller.h
    src/rastercanvas.cpp src/rastercanvas.h
)
set_source_files_properties(qml/Main.qml PROPERTIES QT_RESOURCE_ALIAS Main.qml)
# Canvas 类型在 main.cpp 中注册；关闭缓存生成，保留上下文属性的直接教学写法。
qt_add_qml_module(ch06_rasterization
    URI Chapter06Rasterization VERSION 1.0
    NO_IMPORT_SCAN NO_GENERATE_QMLTYPES NO_CACHEGEN
    QML_FILES qml/Main.qml
)
target_link_libraries(ch06_rasterization PRIVATE rasterizer Qt6::Quick Qt6::QuickControls2)
if(WIN32)
    target_compile_definitions(ch06_rasterization PRIVATE NOMINMAX)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(rasterizer_tests tests/rasterizer_tests.cpp)
    target_link_libraries(rasterizer_tests PRIVATE rasterizer)
    add_test(NAME rasterizer_algorithms COMMAND rasterizer_tests)
    add_executable(controller_tests tests/controller_tests.cpp src/rastercontroller.cpp src/rastercontroller.h)
    target_link_libraries(controller_tests PRIVATE rasterizer)
    add_test(NAME rasterizer_controller COMMAND controller_tests)
endif()
