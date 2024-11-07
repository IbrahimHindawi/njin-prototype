cmake_minimum_required(VERSION 3.10)

set(ProjectNameParam "DefaultProject" CACHE STRING "Command line argument containing the project name.")
project(${ProjectNameParam} VERSION 1.0 LANGUAGES C)
# project(njin VERSION 1.0 LANGUAGES C)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# set(CMAKE_GENERATOR_TOOLSET "ClangCL")
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED True)

include_directories(extern/gl/include)
include_directories(src)
add_subdirectory(extern)
#include core.h
include_directories(extern/haikal/src)
#include generated meta
include_directories(extern/haikal/src/meta/gen)
#include cglm
include_directories(extern/cglm/include)
#include assimp
include_directories(extern/assimp/include)
#include bstring
include_directories(extern/bstring/bstring)

add_executable(${PROJECT_NAME}
    src/win32_njin.c
    # src/sdl2_njin.c
    extern/gl/glad.c
    # extern/gl/gl.c
    # extern/gl/wgl.c
    extern/bstring/bstring/bstrlib.c
    # src/Component.c
    # src/haikal-tests.c
)

# list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
# find_package(SDL2 REQUIRED)
# target_link_libraries(${PROJECT_NAME} SDL2::SDL2 SDL2::SDL2main)
# find_package(cglm CONFIG REQUIRED)
# target_link_libraries(${PROJECT_NAME} PRIVATE cglm::cglm)

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_libraries(${PROJECT_NAME} opengl32.lib)
    target_link_libraries(${PROJECT_NAME} winmm.lib)
    target_link_libraries(${PROJECT_NAME} ${CMAKE_SOURCE_DIR}/extern/assimp/build/lib/assimp-vc142-mtd.lib)
    # target_link_libraries(${PROJECT_NAME} extern/assimp/bin/Debug/assimp-vc143-mtd.dll)
    # set_property(TARGET Lib PROPERTY IMPORTED_LOCATION extern/assimp/bin/Debug/assimp-vc143-mtd.dll)
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources)
