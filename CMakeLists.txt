cmake_minimum_required(VERSION 3.22)
project(WiredMediaPrism VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(WMP_BUILD_TESTS "Build WiredMediaPrism tests" ON)
option(WMP_ENABLE_VALIDATION "Enable Vulkan validation layers" ON)

find_package(Vulkan REQUIRED)

if(WIN32 OR ANDROID)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(LibArchive REQUIRED)
    if(TARGET SDL2::SDL2)
        set(WMP_SDL_TARGET SDL2::SDL2)
    else()
        set(WMP_SDL_TARGET SDL2::SDL2-static)
    endif()
    if(TARGET SDL2::SDL2main)
        set(WMP_SDL_MAIN_TARGET SDL2::SDL2main)
    endif()
    set(WMP_ARCHIVE_TARGET LibArchive::LibArchive)
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
    pkg_check_modules(LIBARCHIVE REQUIRED IMPORTED_TARGET libarchive)
    add_library(wmp_sdl INTERFACE)
    target_link_libraries(wmp_sdl INTERFACE PkgConfig::SDL2)
    set(WMP_SDL_TARGET wmp_sdl)
    set(WMP_SDL_MAIN_TARGET "")
    set(WMP_ARCHIVE_TARGET PkgConfig::LIBARCHIVE)
endif()

add_library(wmp_core
    src/dsp/RingBuffer.hpp
    src/dsp/DSPSnapshot.hpp
    src/dsp/DSPPipeline.cpp
    src/dsp/DSPPipeline.hpp
    src/presets/PackageImporter.cpp
    src/presets/PackageImporter.hpp
)
target_include_directories(wmp_core PUBLIC src)
target_link_libraries(wmp_core PUBLIC ${WMP_ARCHIVE_TARGET} ${CMAKE_DL_LIBS})

add_library(wmp_render
    src/render/VulkanContext.cpp
    src/render/VulkanContext.hpp
)
target_include_directories(wmp_render PUBLIC src)
target_link_libraries(wmp_render PUBLIC Vulkan::Vulkan ${WMP_SDL_TARGET})

add_executable(wmp src/main.cpp src/app/Application.cpp src/app/Application.hpp)
target_link_libraries(wmp PRIVATE ${WMP_SDL_MAIN_TARGET} wmp_core wmp_render ${WMP_SDL_TARGET})

if(WMP_ENABLE_VALIDATION)
    target_compile_definitions(wmp PRIVATE WMP_ENABLE_VALIDATION=1)
endif()

if(WMP_BUILD_TESTS)
    enable_testing()
    add_executable(wmp_tests tests/Main.cpp tests/RingBufferTests.cpp tests/PackageImporterTests.cpp)
    target_link_libraries(wmp_tests PRIVATE wmp_core)
    add_test(NAME wmp_tests COMMAND wmp_tests)
endif()

