cmake_minimum_required(VERSION 3.20)
project(lane_defense LANGUAGES C CXX)

add_executable(console_demo main.cpp)
target_compile_features(console_demo PRIVATE cxx_std_17)

find_package(raylib 5.5 QUIET)
if(NOT raylib_FOUND)
    include(FetchContent)
    set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(raylib
        GIT_REPOSITORY https://github.com/raysan5/raylib.git
        GIT_TAG 5.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(raylib)
endif()

add_executable(raylib_window window.cpp)
target_compile_features(raylib_window PRIVATE cxx_std_17)
target_link_libraries(raylib_window PRIVATE raylib)

add_custom_target(copy_graphics
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/graphics"
            "$<TARGET_FILE_DIR:raylib_window>/graphics"
    VERBATIM
)
add_dependencies(raylib_window copy_graphics)
