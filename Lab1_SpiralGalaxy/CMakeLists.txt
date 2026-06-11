cmake_minimum_required(VERSION 3.16)
project(GalaxyGeneratorCpp CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Поиск пакетов, установленных через vcpkg
find_package(SFML COMPONENTS Graphics Window System REQUIRED)
find_package(ImGui-SFML REQUIRED)

add_executable(GalaxyGeneratorCpp 
    main.cpp
    GalaxyBase.h GalaxyBase.cpp
    SpiralGalaxy.h SpiralGalaxy.cpp
    LenticularGalaxy.h LenticularGalaxy.cpp
)

# Подключение библиотек
target_link_libraries(GalaxyGeneratorCpp PRIVATE SFML::Graphics SFML::Window SFML::System ImGui-SFML::ImGui-SFML)

# Прячем консольное окно на Windows (оставляем только графический интерфейс)
if(WIN32)
    set_target_properties(GalaxyGeneratorCpp PROPERTIES LINK_FLAGS "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
endif()