cmake_minimum_required(VERSION 3.16)
project(HallpassHeroes LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---------------------------------------------------------------------------
# Raylib (downloaded automatically, no manual install needed)
# ---------------------------------------------------------------------------
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()

FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
)
FetchContent_MakeAvailable(raylib)

# raylib's bundled third-party code (miniaudio, jar_mod, GLFW) prints a few
# compiler warnings we can't fix; silence them so the build output only shows
# warnings from the game's own code.
if(MSVC)
    target_compile_options(raylib PRIVATE /w)
else()
    target_compile_options(raylib PRIVATE -w)
endif()

# ---------------------------------------------------------------------------
# Game
# ---------------------------------------------------------------------------
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)
file(GLOB GAME_HEADERS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.h)

add_executable(HallpassHeroes ${GAME_SOURCES} ${GAME_HEADERS})
target_link_libraries(HallpassHeroes PRIVATE raylib)

if(MSVC)
    target_compile_options(HallpassHeroes PRIVATE /W3 /utf-8)
    target_compile_definitions(HallpassHeroes PRIVATE _CRT_SECURE_NO_WARNINGS)
    set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT HallpassHeroes)
else()
    target_compile_options(HallpassHeroes PRIVATE -Wall -Wextra -Wno-missing-field-initializers)
endif()

if(WIN32 AND NOT MSVC)
    # MinGW: link the C/C++ runtime statically so the .exe runs on its own
    target_link_options(HallpassHeroes PRIVATE -static -static-libgcc -static-libstdc++)
endif()

# Copy assets/ next to the executable so sounds/sprites are found at runtime
add_custom_command(TARGET HallpassHeroes POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:HallpassHeroes>/assets
)
