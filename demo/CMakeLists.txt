cmake_minimum_required(VERSION 3.16)
project(cgchart_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

set(cgchart_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." CACHE PATH "IESNoVtk source root")

add_subdirectory("${cgchart_ROOT}" "${CMAKE_BINARY_DIR}/cgchart_build")

find_package(Qt5 REQUIRED COMPONENTS Widgets)

add_executable(cgchart_demo
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    "${cgchart_ROOT}/cgchart/res.qrc"
)

target_include_directories(cgchart_demo PRIVATE
    "${cgchart_ROOT}/share"
    "${cgchart_ROOT}/cgchart"
)

target_link_libraries(cgchart_demo PRIVATE
    cgchart
    Qt5::Widgets
)

if(MSVC)

    target_compile_options(cgchart_demo

        PRIVATE

            /utf-8
            /wd4577
            /wd4467
    )

endif()
