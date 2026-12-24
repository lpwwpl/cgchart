cmake_minimum_required(VERSION 3.16)

project(cgchart_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# ============================================================
# Qt
# ============================================================

find_package(Qt5 5.12.11 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Svg
    OpenGL
    Network
    PrintSupport
)

# ============================================================
# cgchart 源码根目录
#
# 这里只用于找到 cgchart/share/cgchart 头文件。
# Demo 不再编译 cgchart。
# ============================================================

set(
    CGCHART_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/.."
    CACHE PATH
    "cgchart source root"
)

# ============================================================
# 已经编译好的 cgchart
#
# 默认假设：
#
# E:/cgchart/
#   build/
#     cgchart/
#       bin/
#         RelWithDebInfo/
#           cgchart.dll
#           qwt.dll
#           property.dll
#       lib/
#         RelWithDebInfo/
#           cgchart.lib
#
# 可以在 CMake GUI 中修改 CGCHART_BUILD_ROOT。
# ============================================================

set(
    CGCHART_BUILD_ROOT
    "${CGCHART_ROOT}/build/cgchart"
    CACHE PATH
    "cgchart build root"
)

set(
    CGCHART_CONFIG
    "RelWithDebInfo"
    CACHE STRING
    "cgchart build configuration"
)

set(
    CGCHART_BIN_DIR
    "${CGCHART_BUILD_ROOT}/bin/${CGCHART_CONFIG}"
)

set(
    CGCHART_LIB_DIR
    "${CGCHART_BUILD_ROOT}/lib/${CGCHART_CONFIG}"
)

# ============================================================
# Qwt
# ============================================================

set(
    QWT_ROOT
    "${CGCHART_ROOT}/dll/qwt"
    CACHE PATH
    "Qwt root directory"
)

# ============================================================
# PropertyBrowser
# ============================================================

set(
    PROPERTY_ROOT
    "${CGCHART_ROOT}/dll/property"
    CACHE PATH
    "PropertyBrowser root directory"
)

# ============================================================
# 检查头文件目录
# ============================================================

if(NOT EXISTS "${CGCHART_ROOT}/share")
    message(FATAL_ERROR
        "cgchart share directory does not exist:\n"
        "    ${CGCHART_ROOT}/share"
    )
endif()

if(NOT EXISTS "${CGCHART_ROOT}/cgchart")
    message(FATAL_ERROR
        "cgchart source/header directory does not exist:\n"
        "    ${CGCHART_ROOT}/cgchart"
    )
endif()

if(NOT EXISTS "${QWT_ROOT}/include")
    message(FATAL_ERROR
        "Qwt include directory does not exist:\n"
        "    ${QWT_ROOT}/include"
    )
endif()

if(NOT EXISTS "${PROPERTY_ROOT}/include")
    message(FATAL_ERROR
        "PropertyBrowser include directory does not exist:\n"
        "    ${PROPERTY_ROOT}/include"
    )
endif()

# ============================================================
# 已编译好的 cgchart
# ============================================================

if(WIN32)

    set(
        CGCHART_IMPLIB
        "${CGCHART_LIB_DIR}/cgchart.lib"
    )

    set(
        CGCHART_DLL
        "${CGCHART_BIN_DIR}/cgchart.dll"
    )

    if(NOT EXISTS "${CGCHART_IMPLIB}")
        message(FATAL_ERROR
            "cgchart import library does not exist:\n"
            "    ${CGCHART_IMPLIB}\n"
            "Please build cgchart first."
        )
    endif()

    if(NOT EXISTS "${CGCHART_DLL}")
        message(FATAL_ERROR
            "cgchart DLL does not exist:\n"
            "    ${CGCHART_DLL}\n"
            "Please build cgchart first."
        )
    endif()

    add_library(cgchart SHARED IMPORTED GLOBAL)

    set_target_properties(cgchart PROPERTIES

        IMPORTED_IMPLIB
            "${CGCHART_IMPLIB}"

        IMPORTED_LOCATION
            "${CGCHART_DLL}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${CGCHART_ROOT}/cgchart;${CGCHART_ROOT}/share"
    )

elseif(UNIX)

    set(
        CGCHART_SO
        "${CGCHART_LIB_DIR}/libcgchart.so"
    )

    if(NOT EXISTS "${CGCHART_SO}")
        message(FATAL_ERROR
            "cgchart shared library does not exist:\n"
            "    ${CGCHART_SO}\n"
            "Please build cgchart first."
        )
    endif()

    add_library(cgchart SHARED IMPORTED GLOBAL)

    set_target_properties(cgchart PROPERTIES

        IMPORTED_LOCATION
            "${CGCHART_SO}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${CGCHART_ROOT}/cgchart;${CGCHART_ROOT}/share"
    )

else()

    message(FATAL_ERROR
        "Unsupported platform."
    )

endif()

# ============================================================
# Qwt
# ============================================================

add_library(qwt SHARED IMPORTED GLOBAL)

if(WIN32)

    set(
        QWT_IMPLIB
        "${QWT_ROOT}/lib/qwt.lib"
    )

    set(
        QWT_DLL
        "${QWT_ROOT}/bin/qwt.dll"
    )

    if(NOT EXISTS "${QWT_IMPLIB}")
        message(FATAL_ERROR
            "Qwt import library does not exist:\n"
            "    ${QWT_IMPLIB}"
        )
    endif()

    if(NOT EXISTS "${QWT_DLL}")
        message(FATAL_ERROR
            "Qwt DLL does not exist:\n"
            "    ${QWT_DLL}"
        )
    endif()

    set_target_properties(qwt PROPERTIES

        IMPORTED_IMPLIB
            "${QWT_IMPLIB}"

        IMPORTED_LOCATION
            "${QWT_DLL}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${QWT_ROOT}/include/qwt"

        INTERFACE_COMPILE_DEFINITIONS
            QWT_DLL
    )

elseif(UNIX)

    set(
        QWT_SO
        "${QWT_ROOT}/lib/libqwt.so"
    )

    if(NOT EXISTS "${QWT_SO}")
        message(FATAL_ERROR
            "Qwt shared library does not exist:\n"
            "    ${QWT_SO}"
        )
    endif()

    set_target_properties(qwt PROPERTIES

        IMPORTED_LOCATION
            "${QWT_SO}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${QWT_ROOT}/include/qwt"
    )

endif()

# ============================================================
# PropertyBrowser
# ============================================================

add_library(property SHARED IMPORTED GLOBAL)

if(WIN32)

    set(
        PROPERTY_IMPLIB
        "${PROPERTY_ROOT}/lib/property.lib"
    )

    set(
        PROPERTY_DLL
        "${PROPERTY_ROOT}/bin/property.dll"
    )

    if(NOT EXISTS "${PROPERTY_IMPLIB}")
        message(FATAL_ERROR
            "PropertyBrowser import library does not exist:\n"
            "    ${PROPERTY_IMPLIB}"
        )
    endif()

    if(NOT EXISTS "${PROPERTY_DLL}")
        message(FATAL_ERROR
            "PropertyBrowser DLL does not exist:\n"
            "    ${PROPERTY_DLL}"
        )
    endif()

    set_target_properties(property PROPERTIES

        IMPORTED_IMPLIB
            "${PROPERTY_IMPLIB}"

        IMPORTED_LOCATION
            "${PROPERTY_DLL}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${PROPERTY_ROOT}/include/PropertyBrowser"
    )

elseif(UNIX)

    set(
        PROPERTY_SO
        "${PROPERTY_ROOT}/lib/libproperty.so"
    )

    if(NOT EXISTS "${PROPERTY_SO}")
        message(FATAL_ERROR
            "PropertyBrowser shared library does not exist:\n"
            "    ${PROPERTY_SO}"
        )
    endif()

    set_target_properties(property PROPERTIES

        IMPORTED_LOCATION
            "${PROPERTY_SO}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${PROPERTY_ROOT}/include/PropertyBrowser"

        INTERFACE_COMPILE_DEFINITIONS
            QT_QTPROPERTYBROWSER_IMPORT
    )

endif()

# ============================================================
# Demo
# ============================================================

add_executable(
    cgchart_demo

    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

target_include_directories(
    cgchart_demo
    PRIVATE

        "${CGCHART_ROOT}/share"
        "${CGCHART_ROOT}/cgchart"

        "${QWT_ROOT}/include/qwt"
        "${PROPERTY_ROOT}/include/PropertyBrowser"
)

target_link_libraries(
    cgchart_demo
    PRIVATE

        cgchart
        qwt
        property

        Qt5::Core
        Qt5::Gui
        Qt5::Widgets
        Qt5::Svg
        Qt5::OpenGL
        Qt5::Network
        Qt5::PrintSupport
)

# ============================================================
# Demo 输出到 cgchart 的 bin 目录
#
# 这样：
#
# cgchart.dll
# qwt.dll
# property.dll
# cgchart_demo.exe
#
# 会在同一个目录。
# ============================================================

if(WIN32)

    set_target_properties(
        cgchart_demo
        PROPERTIES

            RUNTIME_OUTPUT_DIRECTORY
                "${CGCHART_BIN_DIR}"

            RUNTIME_OUTPUT_DIRECTORY_DEBUG
                "${CGCHART_BUILD_ROOT}/bin/Debug"

            RUNTIME_OUTPUT_DIRECTORY_RELEASE
                "${CGCHART_BUILD_ROOT}/bin/Release"

            RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO
                "${CGCHART_BUILD_ROOT}/bin/RelWithDebInfo"

            RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL
                "${CGCHART_BUILD_ROOT}/bin/MinSizeRel"
    )

elseif(UNIX)

    set_target_properties(
        cgchart_demo
        PROPERTIES

            RUNTIME_OUTPUT_DIRECTORY
                "${CGCHART_BIN_DIR}"
    )

endif()

# ============================================================
# Windows 编码
# ============================================================

if(MSVC)

    target_compile_options(
        cgchart_demo
        PRIVATE
            /utf-8
            /wd4577
            /wd4467
    )

endif()

# ============================================================
# Linux RPATH
# ============================================================

if(UNIX AND NOT APPLE)

    set_target_properties(
        cgchart_demo
        PROPERTIES

            BUILD_RPATH
                "${CGCHART_BIN_DIR};${QWT_ROOT}/lib;${PROPERTY_ROOT}/lib"

            INSTALL_RPATH
                "$ORIGIN"
    )

endif()
