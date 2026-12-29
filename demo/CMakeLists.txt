cmake_minimum_required(VERSION 3.16)

project(cgchart_demo LANGUAGES CXX)

# ============================================================
# C++ / Qt 基础设置
# ============================================================

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(GNUInstallDirs)

# ============================================================
# 查找 cgchart
#
# 自动查找依赖：
# Qt5
# OpenGL
# qwt
# property
# ============================================================

find_package(cgchart CONFIG REQUIRED)

# ============================================================
# Demo
# ============================================================

add_executable(cgchart_demo
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

# ============================================================
# 链接
#
# cgchart::cgchart 自动传递：
# 头文件路径
# 编译宏定义
# Qt / Qwt / PropertyBrowser 依赖
# ============================================================

target_link_libraries(cgchart_demo
    PRIVATE
        cgchart::cgchart
)

# ============================================================
# 输出目录
# ============================================================

set_target_properties(cgchart_demo PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY
        "${CMAKE_BINARY_DIR}/bin"
)

# Visual Studio 多配置输出目录

foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)

    string(TOUPPER "${CONFIG}" CONFIG_UPPER)

    set_target_properties(cgchart_demo PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER}
            "${CMAKE_BINARY_DIR}/bin/${CONFIG}"
    )

endforeach()

# ============================================================
# MSVC 编译选项
# ============================================================

if(MSVC)

    target_compile_options(cgchart_demo
        PRIVATE
            /utf-8
            /wd4577
            /wd4467
    )

endif()

# ============================================================
# Windows
#
# 编译完成后自动复制依赖 DLL
# 方便直接在 Visual Studio 中运行和调试
# ============================================================

if(WIN32)

    add_custom_command(
        TARGET cgchart_demo
        POST_BUILD

        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:cgchart::cgchart>"
            "$<TARGET_FILE:qwt::qwt>"
            "$<TARGET_FILE:property::property>"
            "$<TARGET_FILE_DIR:cgchart_demo>"

        COMMENT
            "Copying cgchart, qwt and property DLLs"

        VERBATIM
    )

endif()

# ============================================================
# Linux RPATH
# ============================================================

if(UNIX AND NOT APPLE)

    set_target_properties(cgchart_demo PROPERTIES

        BUILD_RPATH
            "$<TARGET_FILE_DIR:cgchart::cgchart>;$<TARGET_FILE_DIR:qwt::qwt>;$<TARGET_FILE_DIR:property::property>"

        INSTALL_RPATH
            "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}"

        INSTALL_RPATH_USE_LINK_PATH
            FALSE
    )

endif()

# ============================================================
# Install Demo
# ============================================================

install(
    TARGETS cgchart_demo

    RUNTIME DESTINATION
        ${CMAKE_INSTALL_BINDIR}
)

# ============================================================
# Install dependent libraries
# ============================================================

if(WIN32)

    # Windows:
    # EXE 和 DLL 安装到同一个 bin 目录

    install(
        FILES
            "$<TARGET_FILE:cgchart::cgchart>"
            "$<TARGET_FILE:qwt::qwt>"
            "$<TARGET_FILE:property::property>"

        DESTINATION
            ${CMAKE_INSTALL_BINDIR}
    )

elseif(UNIX AND NOT APPLE)

    # Linux:
    # 可执行程序安装到 bin
    # 动态库安装到 lib

    install(
        FILES
            "$<TARGET_FILE:cgchart::cgchart>"
            "$<TARGET_FILE:qwt::qwt>"
            "$<TARGET_FILE:property::property>"

        DESTINATION
            ${CMAKE_INSTALL_LIBDIR}
    )

endif()

# ============================================================
# 配置信息
# ============================================================

message(STATUS "")
message(STATUS "============================================")
message(STATUS "cgchart_demo configuration")
message(STATUS "============================================")
message(STATUS "Qt version       : ${Qt5Core_VERSION}")
message(STATUS "cgchart cmake    : ${cgchart_DIR}")
message(STATUS "qwt cmake        : ${qwt_DIR}")
message(STATUS "property cmake   : ${property_DIR}")
message(STATUS "Source directory : ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "Binary directory : ${CMAKE_CURRENT_BINARY_DIR}")
message(STATUS "Install prefix   : ${CMAKE_INSTALL_PREFIX}")
message(STATUS "============================================")
message(STATUS "")