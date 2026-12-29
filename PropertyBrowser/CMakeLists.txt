cmake_minimum_required(VERSION 3.16)

project(property
    VERSION 1.0.0
    LANGUAGES CXX
)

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
include(CMakePackageConfigHelpers)

# ============================================================
# Qt
# ============================================================

find_package(Qt5 5.12.11 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
)

# ============================================================
# 输出目录
# ============================================================

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/bin"
)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/lib"
)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/lib"
)

# Visual Studio 多配置生成器
foreach(CONFIG Debug Release RelWithDebInfo MinSizeRel)

    string(TOUPPER "${CONFIG}" CONFIG_UPPER)

    set(
        CMAKE_RUNTIME_OUTPUT_DIRECTORY_${CONFIG_UPPER}
        "${CMAKE_BINARY_DIR}/bin/${CONFIG}"
    )

    set(
        CMAKE_LIBRARY_OUTPUT_DIRECTORY_${CONFIG_UPPER}
        "${CMAKE_BINARY_DIR}/lib/${CONFIG}"
    )

    set(
        CMAKE_ARCHIVE_OUTPUT_DIRECTORY_${CONFIG_UPPER}
        "${CMAKE_BINARY_DIR}/lib/${CONFIG}"
    )

endforeach()

# ============================================================
# PropertyBrowser 源文件
# ============================================================

file(GLOB PROPERTY_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

file(GLOB PROPERTY_HEADERS
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

# QtPropertyBrowser 中还有部分没有扩展名的兼容头，例如：
#
# QtAbstractPropertyBrowser
# QtBrowserItem
# QtVariantProperty
# ...
#
# 保留安装这些文件。
# ============================================================

file(GLOB PROPERTY_FORWARD_HEADERS
    LIST_DIRECTORIES false
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Qt*"
)

# 排除 Qt*.cpp / Qt*.h 等有扩展名文件
# 这里只保留没有扩展名的转发头
list(
    FILTER PROPERTY_FORWARD_HEADERS
    EXCLUDE REGEX "\\.[^/]+$"
)

# ============================================================
# Resource
# ============================================================

set(PROPERTY_RESOURCES)

if(EXISTS
    "${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser.qrc"
)
    list(APPEND PROPERTY_RESOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/qtpropertybrowser.qrc"
    )
endif()

# ============================================================
# PropertyBrowser DLL / SO
# ============================================================

add_library(property SHARED

    ${PROPERTY_SOURCES}
    ${PROPERTY_HEADERS}
    ${PROPERTY_FORWARD_HEADERS}
    ${PROPERTY_RESOURCES}
)

# 在当前工程内部可以使用：
#
# property::property
#
add_library(property::property ALIAS property)

# ============================================================
# Qt MOC
#
# PropertyBrowser 中大量类包含 Q_OBJECT：
#
# QtVariantPropertyManager
# QtStringPropertyManager
# QtAbstractEditorFactoryBase
# ...
#
# 必须让 AUTOMOC 处理。
# ============================================================

set_target_properties(property PROPERTIES

    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)

# ============================================================
# Windows DLL 导出
#
# 关键设置：
#
# WINDOWS_EXPORT_ALL_SYMBOLS
#
# 让 MSVC 自动生成 DLL 导出符号。
#
# 这对于 Qt MOC 生成的：
#
# staticMetaObject
# qt_metacall
# qt_metacast
#
# 尤其重要。
# ============================================================

# ============================================================
# Include
# ============================================================

target_include_directories(property

    PUBLIC

        # PropertyBrowser 自己编译时
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>

        # install 后：
        #
        # include/PropertyBrowser/
        #
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/PropertyBrowser>
)

# ============================================================
# PropertyBrowser DLL import / export
#
# 编译 property.dll：
#
# QT_QTPROPERTYBROWSER_EXPORT
#
# 使用 property.dll：
#
# QT_QTPROPERTYBROWSER_IMPORT
#
# ============================================================

if(WIN32)

    target_compile_definitions(property

        PRIVATE
            QT_QTPROPERTYBROWSER_EXPORT

        INTERFACE
            QT_QTPROPERTYBROWSER_IMPORT
    )

endif()

# ============================================================
# Windows 公共定义
# ============================================================

if(WIN32)

    target_compile_definitions(property

        PUBLIC
            NOMINMAX
            _USE_MATH_DEFINES
    )

endif()

# ============================================================
# Qt 链接
# ============================================================

target_link_libraries(property

    PUBLIC

        Qt5::Core
        Qt5::Gui
        Qt5::Widgets
)

# ============================================================
# MSVC
# ============================================================

if(MSVC)

    target_compile_options(property

        PRIVATE

            /utf-8
            /wd4577
            /wd4467
    )

endif()

# ============================================================
# Linux
# ============================================================

if(UNIX AND NOT APPLE)

    set_target_properties(property PROPERTIES

        INSTALL_RPATH "$ORIGIN"
    )

endif()

# ============================================================
# Install property.dll / property.lib / libproperty.so
#
# Windows:
#
# <prefix>/
# ├── bin/
# │   └── property.dll
# └── lib/
#     └── property.lib
#
# Linux:
#
# <prefix>/
# └── lib/
#     └── libproperty.so
#
# ============================================================

install(

    TARGETS property

    EXPORT propertyTargets

    RUNTIME DESTINATION
        ${CMAKE_INSTALL_BINDIR}

    LIBRARY DESTINATION
        ${CMAKE_INSTALL_LIBDIR}

    ARCHIVE DESTINATION
        ${CMAKE_INSTALL_LIBDIR}
)

# ============================================================
# 安装 .h
#
# 最终：
#
# include/
# └── PropertyBrowser/
#     ├── qtpropertybrowser.h
#     ├── qtpropertymanager.h
#     ├── qteditorfactory.h
#     └── ...
# ============================================================

install(

    FILES

        ${PROPERTY_HEADERS}

    DESTINATION

        ${CMAKE_INSTALL_INCLUDEDIR}/PropertyBrowser
)

# ============================================================
# 安装无扩展名 Qt* 转发头
# ============================================================

if(PROPERTY_FORWARD_HEADERS)

    install(

        FILES

            ${PROPERTY_FORWARD_HEADERS}

        DESTINATION

            ${CMAKE_INSTALL_INCLUDEDIR}/PropertyBrowser
    )

endif()

# ============================================================
# 导出 CMake Target
#
# 安装后会生成：
#
# lib/cmake/property/propertyTargets.cmake
#
# 导入目标：
#
# property::property
# ============================================================

install(

    EXPORT propertyTargets

    FILE
        propertyTargets.cmake

    NAMESPACE
        property::

    DESTINATION
        ${CMAKE_INSTALL_LIBDIR}/cmake/property
)

# ============================================================
# Build tree target
# ============================================================

export(

    EXPORT propertyTargets

    FILE
        "${CMAKE_CURRENT_BINARY_DIR}/propertyTargets.cmake"

    NAMESPACE
        property::
)


# ============================================================
# CMake Package Config
# ============================================================

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/propertyConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/propertyConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/property
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/propertyConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/propertyConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/propertyConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/property
)

# ============================================================
# 配置信息
# ============================================================

message(STATUS "")
message(STATUS "============================================")
message(STATUS "PropertyBrowser configuration")
message(STATUS "============================================")
message(STATUS "Qt version        : ${Qt5Core_VERSION}")
message(STATUS "Source directory  : ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "Binary directory  : ${CMAKE_CURRENT_BINARY_DIR}")
message(STATUS "Install prefix    : ${CMAKE_INSTALL_PREFIX}")

if(WIN32)
    message(STATUS "Library type      : Windows DLL")
    message(STATUS "DLL export macro  : QT_QTPROPERTYBROWSER_EXPORT")
elseif(UNIX)
    message(STATUS "Library type      : Linux shared library")
endif()

message(STATUS "============================================")
message(STATUS "")