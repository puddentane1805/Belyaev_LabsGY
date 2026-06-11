cmake_minimum_required(VERSION 3.16)
project(PathfinderCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 3 COMPONENTS Graphics Window System QUIET)
if(NOT SFML_FOUND)
    find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)
endif()

set(SOURCES
    src/main.cpp
    src/PathfinderProcessor.cpp
    src/CustomCv.cpp
)

add_executable(PathfinderCpp ${SOURCES})

if(TARGET SFML::Graphics)
    target_link_libraries(PathfinderCpp PRIVATE SFML::Graphics SFML::Window SFML::System)
else()
    target_link_libraries(PathfinderCpp PRIVATE sfml-graphics sfml-window sfml-system)
endif()

if(WIN32)
    target_link_libraries(PathfinderCpp PRIVATE comdlg32)
endif()
