cmake_minimum_required(VERSION 3.21)
project(GraphicsLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 OpenGL)
qt_standard_project_setup()
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 只扫描手写源文件所在的目录，避免把构建目录里的自动生成代码重复编译。
file(GLOB sources CONFIGURE_DEPENDS Core/*.cpp Core/*.h Chapter*/*.cpp Chapter*/*.h)
file(GLOB resources CONFIGURE_DEPENDS
    Ui/*.qml Ui/*.svg Ui/*.js Chapter*/*.js Chapter*/*.vert Chapter*/*.frag
    Chapter*/*.glsl Chapter*/*.png Chapter*/*.txt
    Chapter*/*.geom Chapter*/*.tesc Chapter*/*.tese Chapter*/*.comp)

# 每章在仓库里只有一份笔记。资源名统一为 ASCII，方便运行时按章号查找。
set(LAB_NOTES "${CMAKE_CURRENT_SOURCE_DIR}/../../计算机图形学编程-精华笔记"
    CACHE PATH "Directory containing chapter Markdown and SVG files")
foreach(number RANGE 2 16)
    set(id "${number}")
    if(number LESS 10)
        set(id "0${number}")
    endif()
    file(GLOB chapterNote CONFIGURE_DEPENDS "${LAB_NOTES}/*${id}*.md")
    set(diagram "${LAB_NOTES}/assets/Chapter${id}.svg")
    if(NOT chapterNote OR NOT EXISTS "${diagram}")
        message(FATAL_ERROR "Missing chapter ${number} in ${LAB_NOTES}")
    endif()
    set_source_files_properties("${chapterNote}" PROPERTIES QT_RESOURCE_ALIAS "Notes/Chapter${id}.md")
    set_source_files_properties("${diagram}" PROPERTIES QT_RESOURCE_ALIAS "Notes/Chapter${id}.svg")
    list(APPEND resources "${chapterNote}" "${diagram}")
endforeach()

# 图形程序和界面测试共享同一份对象代码及 Qt 资源，源码阅读器也用这些文件。
add_library(LabContent OBJECT ${sources})
target_include_directories(LabContent PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(LabContent PUBLIC Qt6::Quick Qt6::QuickControls2 Qt6::OpenGL)
qt_add_resources(LabContent courses PREFIX "/" BASE "${CMAKE_CURRENT_SOURCE_DIR}"
    FILES ${resources} ${sources} Main.cpp)

qt_add_executable(GraphicsLab WIN32 Main.cpp)
target_link_libraries(GraphicsLab PRIVATE LabContent)

option(LAB_TESTS "Build teaching example tests" OFF)
if(LAB_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    foreach(test GeometryTest LabTest)
        qt_add_executable(${test} Tests/${test}.cpp)
        set_target_properties(${test} PROPERTIES WIN32_EXECUTABLE FALSE)
        target_link_libraries(${test} PRIVATE LabContent Qt6::Test)
        add_test(NAME ${test} COMMAND ${test} -o "${test}.log,txt" -o -,txt)
        set_tests_properties(${test} PROPERTIES ENVIRONMENT "QT_FORCE_STDERR_LOGGING=1")
    endforeach()
endif()
