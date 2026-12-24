cmake_minimum_required(VERSION 3.16)

project(cgchart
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

find_package(OpenGL REQUIRED)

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

# Visual Studio Debug / Release 输出到相同规则目录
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
# Qwt / PropertyBrowser install 根目录
#
# 默认：
#
# dll/qwt/
#   include/
#   lib/
#   bin/
#
# dll/property/
#   include/
#   lib/
#   bin/
#
# CMake GUI 中只需要修改：
#
# QWT_ROOT
# PROPERTY_ROOT
# ============================================================

set(
    QWT_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/dll/qwt"
    CACHE PATH
    "Qwt install root directory"
)

set(
    PROPERTY_ROOT
    "${CMAKE_CURRENT_SOURCE_DIR}/dll/property"
    CACHE PATH
    "PropertyBrowser install root directory"
)

message(STATUS "")
message(STATUS "============================================")
message(STATUS "Third party libraries")
message(STATUS "QWT_ROOT      = ${QWT_ROOT}")
message(STATUS "PROPERTY_ROOT = ${PROPERTY_ROOT}")
message(STATUS "============================================")
message(STATUS "")

# ============================================================
# 检查头文件目录
# ============================================================

if(NOT EXISTS "${QWT_ROOT}/include")
    message(FATAL_ERROR
        "Qwt include directory does not exist:\n"
        "    ${QWT_ROOT}/include\n"
        "Please set QWT_ROOT to Qwt install directory."
    )
endif()

if(NOT EXISTS "${PROPERTY_ROOT}/include")
    message(FATAL_ERROR
        "PropertyBrowser include directory does not exist:\n"
        "    ${PROPERTY_ROOT}/include\n"
        "Please set PROPERTY_ROOT to PropertyBrowser install directory."
    )
endif()

# ============================================================
# Qwt
#
# IMPORTED:
# cgchart 只链接已经编译好的 Qwt
# 不重新编译 Qwt
# ============================================================

add_library(qwt SHARED IMPORTED GLOBAL)

# ------------------------------------------------------------
# Windows
# ------------------------------------------------------------

if(WIN32)

    set(QWT_IMPLIB
        "${QWT_ROOT}/lib/qwt.lib"
    )

    set(QWT_DLL
        "${QWT_ROOT}/bin/qwt.dll"
    )

    if(NOT EXISTS "${QWT_IMPLIB}")
        message(FATAL_ERROR
            "Qwt import library does not exist:\n"
            "    ${QWT_IMPLIB}\n"
            "Expected directory structure:\n"
            "    QWT_ROOT/include\n"
            "    QWT_ROOT/lib/qwt.lib\n"
            "    QWT_ROOT/bin/qwt.dll"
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
        "QWT_DLL"
    )

# ------------------------------------------------------------
# Linux
# ------------------------------------------------------------

elseif(UNIX)

    set(QWT_SO
        "${QWT_ROOT}/lib/libqwt.so"
    )

    if(NOT EXISTS "${QWT_SO}")
        message(FATAL_ERROR
            "Qwt shared library does not exist:\n"
            "    ${QWT_SO}\n"
            "Expected directory structure:\n"
            "    QWT_ROOT/include\n"
            "    QWT_ROOT/lib/libqwt.so"
        )
    endif()

    set_target_properties(qwt PROPERTIES

        IMPORTED_LOCATION
            "${QWT_SO}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${QWT_ROOT}/include/qwt"
    )

else()

    message(FATAL_ERROR
        "Unsupported platform."
    )

endif()

# ============================================================
# PropertyBrowser
#
# IMPORTED:
# cgchart 只链接已经编译好的 PropertyBrowser
# 不重新编译 PropertyBrowser
# ============================================================

add_library(property SHARED IMPORTED GLOBAL)

# ------------------------------------------------------------
# Windows
# ------------------------------------------------------------

if(WIN32)

    set(PROPERTY_IMPLIB
        "${PROPERTY_ROOT}/lib/property.lib"
    )

    set(PROPERTY_DLL
        "${PROPERTY_ROOT}/bin/property.dll"
    )

    if(NOT EXISTS "${PROPERTY_IMPLIB}")
        message(FATAL_ERROR
            "PropertyBrowser import library does not exist:\n"
            "    ${PROPERTY_IMPLIB}\n"
            "Expected directory structure:\n"
            "    PROPERTY_ROOT/include\n"
            "    PROPERTY_ROOT/lib/property.lib\n"
            "    PROPERTY_ROOT/bin/property.dll"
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

# ------------------------------------------------------------
# Linux
# ------------------------------------------------------------

elseif(UNIX)

    set(PROPERTY_SO
        "${PROPERTY_ROOT}/lib/libproperty.so"
    )

    if(NOT EXISTS "${PROPERTY_SO}")
        message(FATAL_ERROR
            "PropertyBrowser shared library does not exist:\n"
            "    ${PROPERTY_SO}\n"
            "Expected directory structure:\n"
            "    PROPERTY_ROOT/include\n"
            "    PROPERTY_ROOT/lib/libproperty.so"
        )
    endif()

    set_target_properties(property PROPERTIES

        IMPORTED_LOCATION
            "${PROPERTY_SO}"

        INTERFACE_INCLUDE_DIRECTORIES
            "${PROPERTY_ROOT}/include/PropertyBrowser"

		INTERFACE_COMPILE_DEFINITIONS
			"QT_QTPROPERTYBROWSER_IMPORT"
    )

endif()

# ============================================================
# cgchart 源文件
# ============================================================

set(cgchart_SOURCES

    cgchart/AberrationWidget.cpp
    cgchart/contours.cpp
    cgchart/DeformationWidget.cpp
    cgchart/DistortionWidget.cpp
    cgchart/FieldViewWidget.cpp
    cgchart/FootprintWidget.cpp

    cgchart/IESCartesianWidget.cpp
    cgchart/IESIsoWidget.cpp
    cgchart/IESLoader.cpp
    cgchart/IESPolarWidget.cpp

    cgchart/isoluxdialog.cpp
    cgchart/MTFViewWidget.cpp
    cgchart/newfiledialog.cpp

    cgchart/PlotBase.cpp
    cgchart/PlotSetting.cpp

    cgchart/polardialog.cpp

    cgchart/QwtPropertyBrowser.cpp

	cgchart/FieldViewWidgets.cpp

    cgchart/SimplePropertyBrowser.cpp

    cgchart/SpotDiagramWidget.cpp

    cgchart/StringEditorFactory.cpp
    cgchart/StringEditWithButton.cpp

    cgchart/TableItemDelegate.cpp

    cgchart/threeDdialog.cpp

    cgchart/ThirdAberrationPlot.cpp

    cgchart/ColorBarWidget.cpp

	cgchart/chartWidget.cpp
    cgchart/FieldGlyphWidget.cpp
    cgchart/ConeViewWidget.cpp
    cgchart/JonesViewWidget.cpp
    cgchart/CircleViewWidget.cpp
    cgchart/LineViewWidget.cpp
)

# ============================================================
# cgchart 头文件
# ============================================================

set(cgchart_HEADERS

    cgchart/AberrationWidget.h
    cgchart/common.h
    cgchart/contours.h

    cgchart/DeformationWidget.h
    cgchart/DistortionWidget.h
    cgchart/FieldViewWidget.h
    cgchart/FootprintWidget.h

    cgchart/IESCartesianWidget.h
    cgchart/IESIsoWidget.h
    cgchart/IESLoader.h
    cgchart/IESPolarWidget.h

    cgchart/isoluxdialog.h
    cgchart/MTFViewWidget.h
    cgchart/newfiledialog.h

    cgchart/PlotBase.h
    cgchart/PlotSetting.h

    cgchart/polardialog.h

    cgchart/QwtPropertyBrowser.h

	share/chartWidget.h
	share/DataStruct.h

    cgchart/SimplePropertyBrowser.h

    cgchart/SpotDiagramWidget.h

    cgchart/StringEditWithButton.h
    cgchart/StringEditorFactory.h

    cgchart/TableItemDelegate.h

    cgchart/threeDdialog.h

    cgchart/nanoflann.hpp
    cgchart/tiny_ies.hpp

    cgchart/ThirdAberrationPlot.h

    cgchart/cgchartExport.h

    cgchart/ColorBarWidget.h
    cgchart/ColorBarPalette.h
    cgchart/ColorBarScale.h
	cgchart/FieldViewWidgets.h


    cgchart/FieldGlyphWidget.h
    cgchart/ConeViewWidget.h
    cgchart/JonesViewWidget.h
    cgchart/CircleViewWidget.h
    cgchart/LineViewWidget.h

    cgchart/AxisRangeUtils.h
    share/DataStruct.h
)

# ============================================================
# UI
# ============================================================

set(cgchart_UI

    cgchart/isoluxdialog.ui
    cgchart/newfile.ui
    cgchart/polardialog.ui
    cgchart/threeddialog.ui
)

# ============================================================
# Resource
# ============================================================

set(cgchart_RESOURCES

    cgchart/res.qrc

    cgchart/resources/qss/dark_style_sheet/qdarkstyle/style.qrc

    cgchart/resources/qss/light_style_sheet/qlightstyle/lightstyle.qrc
)

# ============================================================
# cgchart DLL / SO
# ============================================================

add_library(cgchart SHARED

    ${cgchart_SOURCES}
    ${cgchart_HEADERS}
    ${cgchart_UI}
    ${cgchart_RESOURCES}
)

# ============================================================
# cgchart include
# ============================================================

target_include_directories(cgchart

    PUBLIC

        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/cgchart>
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/share>

        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/cgchart>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/share>
)

# ============================================================
# cgchart compile definitions
# ============================================================

target_compile_definitions(cgchart

    PRIVATE

        cgchart_BUILD_DLL
)

target_compile_definitions(cgchart

    PUBLIC
		QT_QTPROPERTYBROWSER_IMPORT
        USE_QT
        QT_DISABLE_DEPRECATED_BEFORE=0
)

# ============================================================
# Windows
# ============================================================

if(WIN32)

    target_compile_definitions(cgchart

        PUBLIC

            NOMINMAX
            _USE_MATH_DEFINES
    )

endif()

# ============================================================
# MSVC
# ============================================================

if(MSVC)

    target_compile_options(cgchart

        PRIVATE

            /utf-8
            /wd4577
            /wd4467
    )

endif()

# ============================================================
# 链接
# ============================================================

target_link_libraries(cgchart

    PUBLIC

        Qt5::Core
        Qt5::Gui
        Qt5::Widgets
        Qt5::Svg
        Qt5::OpenGL
        Qt5::Network
        Qt5::PrintSupport

        OpenGL::GL

        qwt
        property
)

# ============================================================
# Windows:
# cgchart 编译完成后自动复制 qwt.dll / property.dll
#
# 最终：
#
# build/bin/Release/
#   cgchart.dll
#   qwt.dll
#   property.dll
#
# ============================================================

if(WIN32)

    add_custom_command(

        TARGET cgchart
        POST_BUILD

        COMMAND
            ${CMAKE_COMMAND}
            -E
            copy_if_different
            "${QWT_DLL}"
            "$<TARGET_FILE_DIR:cgchart>"

        COMMAND
            ${CMAKE_COMMAND}
            -E
            copy_if_different
            "${PROPERTY_DLL}"
            "$<TARGET_FILE_DIR:cgchart>"

        COMMENT
            "Copying qwt.dll and property.dll to cgchart output directory"

        VERBATIM
    )

endif()

# ============================================================
# Linux RPATH
#
# install 后如果：
#
# lib/
#   libcgchart.so
#   libqwt.so
#   libproperty.so
#
# cgchart 可以从自身目录寻找依赖库。
# ============================================================

if(UNIX AND NOT APPLE)

    set_target_properties(cgchart PROPERTIES

        BUILD_RPATH
            "${QWT_ROOT}/lib;${PROPERTY_ROOT}/lib"

        INSTALL_RPATH
            "$ORIGIN"

        INSTALL_RPATH_USE_LINK_PATH
            TRUE
    )

endif()

# ============================================================
# 安装 cgchart
# ============================================================

install(

    TARGETS cgchart

    EXPORT cgchartTargets

    RUNTIME DESTINATION
        ${CMAKE_INSTALL_BINDIR}

    LIBRARY DESTINATION
        ${CMAKE_INSTALL_LIBDIR}

    ARCHIVE DESTINATION
        ${CMAKE_INSTALL_LIBDIR}
)

# ============================================================
# 安装公共头文件
# ============================================================

install(

    FILES

        share/DataStruct.h
    DESTINATION

        ${CMAKE_INSTALL_INCLUDEDIR}/share
)

# ============================================================
# 安装 cgchart 头文件
# ============================================================

foreach(HEADER ${cgchart_HEADERS})

    if(HEADER MATCHES "^cgchart/")

        install(

            FILES
                "${HEADER}"

            DESTINATION
                ${CMAKE_INSTALL_INCLUDEDIR}/cgchart
        )

    endif()

endforeach()

# ============================================================
# 导出 cgchart target
# ============================================================

install(

    EXPORT cgchartTargets

    FILE
        cgchartTargets.cmake

    NAMESPACE
        cgchart::

    DESTINATION
        ${CMAKE_INSTALL_LIBDIR}/cmake/cgchart
)

# ============================================================
# 配置信息
# ============================================================

message(STATUS "")
message(STATUS "============================================")
message(STATUS "cgchart configuration")
message(STATUS "============================================")
message(STATUS "Qt version        : ${Qt5Core_VERSION}")
message(STATUS "Qwt root          : ${QWT_ROOT}")
message(STATUS "Property root     : ${PROPERTY_ROOT}")

if(WIN32)

    message(STATUS "Qwt lib           : ${QWT_IMPLIB}")
    message(STATUS "Qwt dll           : ${QWT_DLL}")

    message(STATUS "Property lib      : ${PROPERTY_IMPLIB}")
    message(STATUS "Property dll      : ${PROPERTY_DLL}")

elseif(UNIX)

    message(STATUS "Qwt so            : ${QWT_SO}")
    message(STATUS "Property so       : ${PROPERTY_SO}")

endif()

message(STATUS "============================================")
message(STATUS "")
