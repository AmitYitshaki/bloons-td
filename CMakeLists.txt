# Bloons TD (ECS) — build definition.
# Everything needed to build is inside this repository: the course engine (engine/),
# vendored SDL3 / SDL3_image / Box2D sources (external/) and the assets (assets/).
cmake_minimum_required(VERSION 3.26)
project(bloons_td LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# No C++20 modules are used. Turning the module scan off also avoids a GCC 15 failure
# when the project path contains non-ASCII characters (docs/decisions.md D37).
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

option(BLOONS_BUILD_TESTS "Build the test executables in tests/" OFF)

# ---------------------------------------------------------------------------
# Third-party libraries (static, built from the vendored sources)
# ---------------------------------------------------------------------------
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
set(SDL_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(external/SDL EXCLUDE_FROM_ALL)

# PNG is decoded by the stb_image backend bundled with SDL_image, so no other image
# library is needed. Formats that would require extra libraries are switched off.
set(SDLIMAGE_VENDORED OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_DEPS_SHARED OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_PNG_LIBPNG OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
add_subdirectory(external/SDL_image EXCLUDE_FROM_ALL)

# Same Box2D options as the course project (bagel27 CMakeLists.txt, lecture 7).
set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(BOX2D_DOCS OFF CACHE BOOL "" FORCE)
set(BOX2D_PROFILE OFF CACHE BOOL "" FORCE)
set(BOX2D_VALIDATE OFF CACHE BOOL "" FORCE)
add_subdirectory(external/box2d EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# Game code: everything in src/ except main.cpp is a static library, so the game
# executable and the tests link exactly the same code.
# ---------------------------------------------------------------------------
file(GLOB_RECURSE BLOONS_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM BLOONS_SOURCES "${PROJECT_SOURCE_DIR}/src/core/main.cpp")

add_library(bloons_core STATIC ${BLOONS_SOURCES})
target_include_directories(bloons_core PUBLIC "${PROJECT_SOURCE_DIR}/src")
# The engine is included as a system header: its warnings are not ours to fix (D04).
target_include_directories(bloons_core SYSTEM PUBLIC "${PROJECT_SOURCE_DIR}/engine")
target_link_libraries(bloons_core PUBLIC SDL3-static SDL3_image-static box2d::box2d)
if(WIN32)
    target_link_libraries(bloons_core PRIVATE psapi)
endif()
if(MSVC)
    target_compile_options(bloons_core PUBLIC /W4)
else()
    target_compile_options(bloons_core PUBLIC -Wall -Wextra -Wpedantic)
endif()

add_executable(bloons_td src/core/main.cpp)
target_link_libraries(bloons_td PRIVATE bloons_core)

# The game loads assets relative to its executable (SDL_GetBasePath), so the assets
# folder is copied next to the executable after every build, for Debug and Release alike.
add_custom_command(TARGET bloons_td POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${PROJECT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:bloons_td>/assets"
        COMMAND ${CMAKE_COMMAND}
        "-DCONFIG_SOURCE=${PROJECT_SOURCE_DIR}/config/game.cfg"
        "-DCONFIG_DESTINATION=$<TARGET_FILE_DIR:bloons_td>/game.cfg"
        -P "${PROJECT_SOURCE_DIR}/cmake/seed-game-config.cmake"
        VERBATIM)

# Optional replay of a full game through SDL input. Its logs are isolated from manual play.
add_executable(performance_replay EXCLUDE_FROM_ALL tests/performance_replay.cpp)
target_link_libraries(performance_replay PRIVATE bloons_core)
set_target_properties(performance_replay PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/replay")
add_custom_command(TARGET performance_replay POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
        "${PROJECT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:performance_replay>/assets")

# ---------------------------------------------------------------------------
# Tests (off by default; enable with -DBLOONS_BUILD_TESTS=ON or the "tests" preset)
# ---------------------------------------------------------------------------
if(BLOONS_BUILD_TESTS)
    enable_testing()

    add_executable(simulation_test tests/simulation_test.cpp)
    target_link_libraries(simulation_test PRIVATE bloons_core)
    add_test(NAME simulation_test COMMAND simulation_test)

    add_executable(render_smoke tests/render_smoke.cpp)
    target_link_libraries(render_smoke PRIVATE bloons_core)
    add_custom_command(TARGET render_smoke POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            "${PROJECT_SOURCE_DIR}/assets"
            "$<TARGET_FILE_DIR:render_smoke>/assets")
endif()
