cmake_minimum_required(VERSION 3.16)

project(qwt VERSION 6.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

find_package(Qt5 5.12.11 REQUIRED COMPONENTS
    Core
    Gui
    Widgets
    Svg
    OpenGL
    PrintSupport
    Concurrent
)

find_package(OpenGL REQUIRED)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")

file(GLOB QWT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

file(GLOB QWT_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.h"
)

add_library(qwt SHARED
    ${QWT_SOURCES}
    ${QWT_HEADERS}
)

add_library(qwt::qwt ALIAS qwt)

set_target_properties(qwt PROPERTIES
    AUTOMOC ON
    AUTOUIC ON
    AUTORCC ON
)

target_include_directories(qwt
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}/qwt>
)

# ============================================================
# Qwt DLL
#
# qwt_global.h:
#
# QWT_DLL + QWT_MAKEDLL -> Q_DECL_EXPORT
# QWT_DLL               -> Q_DECL_IMPORT
# ============================================================

target_compile_definitions(qwt
    PUBLIC
        QWT_DLL

    PRIVATE
        QWT_MAKEDLL
)

target_link_libraries(qwt
    PUBLIC
        Qt5::Core
        Qt5::Gui
        Qt5::Widgets
        Qt5::Svg
        Qt5::OpenGL
        Qt5::PrintSupport
        Qt5::Concurrent
        OpenGL::GL
)

if(WIN32)

    target_compile_definitions(qwt
        PUBLIC
            NOMINMAX
            _USE_MATH_DEFINES
    )

endif()

if(MSVC)

    target_compile_options(qwt
        PRIVATE
            /utf-8
            /wd4577
            /wd4467
    )

endif()

if(UNIX AND NOT APPLE)

    set_target_properties(qwt PROPERTIES
        INSTALL_RPATH "$ORIGIN"
    )

endif()

# ============================================================
# Install
# ============================================================

install(
    TARGETS qwt
    EXPORT qwtTargets

    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(
    FILES ${QWT_HEADERS}
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qwt
)

install(
    EXPORT qwtTargets
    FILE qwtTargets.cmake
    NAMESPACE qwt::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/qwt
)

export(
    EXPORT qwtTargets
    FILE "${CMAKE_CURRENT_BINARY_DIR}/qwtTargets.cmake"
    NAMESPACE qwt::
)

# ============================================================
# CMake Package Config
# ============================================================
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/qwtConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/qwtConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/qwt
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/qwtConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/qwtConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/qwtConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/qwt
)
