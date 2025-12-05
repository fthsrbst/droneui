cmake_minimum_required(VERSION 3.16)
project(droneui LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Try Qt6 first, fall back to Qt5 if needed
find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 COMPONENTS Widgets REQUIRED)
endif()

set(SOURCES
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
)

if(Qt6_FOUND)
    qt_add_executable(droneui
        ${SOURCES}
    )
    target_link_libraries(droneui PRIVATE Qt6::Widgets)
else()
    add_executable(droneui
        ${SOURCES}
    )
    target_link_libraries(droneui PRIVATE Qt5::Widgets)
endif()

install(TARGETS droneui RUNTIME DESTINATION bin)
