cmake_minimum_required(VERSION 3.16)

project(guild VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(GUILD_BUILD_TESTS "Build unit tests" ON)

find_package(Qt6 REQUIRED COMPONENTS Core Test)
find_package(Qt6 QUIET OPTIONAL_COMPONENTS Gui Qml Quick QuickControls2)

if(TARGET Qt6::Gui AND TARGET Qt6::Qml AND TARGET Qt6::Quick AND TARGET Qt6::QuickControls2)
    set(GUILD_BUILD_GUI ON)
else()
    set(GUILD_BUILD_GUI OFF)
    message(STATUS "Qt Quick was not found, guild-gui will not be built")
endif()

set(CMAKE_AUTOMOC ON)

if(GUILD_BUILD_TESTS)
    enable_testing()
endif()

add_subdirectory(libs)
add_subdirectory(apps)

find_program(CLANG_FORMAT_EXECUTABLE NAMES clang-format)
if(CLANG_FORMAT_EXECUTABLE)
    file(GLOB_RECURSE GUILD_FORMAT_FILES
        ${CMAKE_SOURCE_DIR}/libs/*.h
        ${CMAKE_SOURCE_DIR}/libs/*.cpp
        ${CMAKE_SOURCE_DIR}/apps/*.h
        ${CMAKE_SOURCE_DIR}/apps/*.cpp
    )
    add_custom_target(format
        COMMAND ${CLANG_FORMAT_EXECUTABLE} -i ${GUILD_FORMAT_FILES}
        WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
    )
endif()
