include(ExternalProject)
cmake_minimum_required(VERSION 3.30)

project(njin VERSION 1.0 LANGUAGES C)
# configure_file(njin.h.in njin.h)
# set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED True)
# set(UNITY_BUILD True)

# assimp config
set(BUILD_SHARED_LIBS OFF)
set(ASSIMP_BUILD_TESTS OFF)
set(ASSIMP_BUILD_ASSIMP_VIEW OFF)
set(ASSIMP_INSTALL OFF)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF)
set(ASSIMP_BUILD_FBX_IMPORTER ON)

option(ASSIMP_FORCE_BUILD_RELEASE "Build Assimp in Release mode" ON)

if(ASSIMP_FORCE_BUILD_RELEASE)
    set(CMAKE_BUILD_TYPE_BACKUP "${CMAKE_BUILD_TYPE}")
    set(CMAKE_BUILD_TYPE Release)
    add_subdirectory(extern extern_release)  # use unique build dir!
    set(CMAKE_BUILD_TYPE "${CMAKE_BUILD_TYPE_BACKUP}")
else()
    add_subdirectory(extern)
endif()

include_directories(src)
# include_directories(extern/haikal/src/meta/gen)
include_directories(extern/haikal/src/meta_arena/gen)
include_directories(extern/bstring/bstring)

# target_include_directories(${PROJECT_NAME} PRIVATE extern/cglm/include)
include_directories(extern/cglm/include)
# include_directories(extern/assimp/include)
include_directories(extern/gl/include)

# CMake doesn't re-run lol
# file(GLOB MODEL_SOURCES "src/models/*.c")

set(SOURCE 
    # engine
    # src/sdl2_njin.c
    src/win32_njin.c
    src/njin.c
    src/gamestate.c
    src/sops.c
    src/physics.c
    src/shops.c
    src/strops.c
    src/primitives.c
    src/log.c
    # string
    src/string8.c
    src/string8_containers.c
    src/string8slice.c
    src/string8slice_containers.c
    # external
    extern/gl/glad.c
    extern/bstring/bstring/bstrlib.c
    # models
    src/models/angel.c
    src/models/box.c
    src/models/circle.c
    src/models/column.c
    src/models/ground.c
    src/models/square.c
    src/models/wall.c
    src/models/sprite.c
    src/models/slash.c
    src/models/slashf.c
    src/models/slashp.c
    src/models/slasht.c
    src/models/slashu.c
)

add_executable(${PROJECT_NAME}
    ${SOURCE}
)

# add_definitions(-DVSYNC)
add_definitions(-DLOGTIMING)
# add_definitions(-DCOOK)
# add_definitions(-DLOG)
# add_definitions(-DDEBUGRENDER)
# add_definitions(-DMRT)

# list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
# find_package(SDL2 REQUIRED)
# target_link_libraries(${PROJECT_NAME} SDL2::SDL2 SDL2::SDL2main)
# find_package(cglm CONFIG REQUIRED)
# target_link_libraries(${PROJECT_NAME} PRIVATE cglm::cglm)
# set_target_properties(${PROJECT_NAME} PROPERTIES UNITY_BUILD_ON)

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
    target_link_libraries(${PROJECT_NAME} opengl32.lib)
    target_link_libraries(${PROJECT_NAME} winmm.lib)
    # set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    # set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    # set(ASSIMP_INJECT_DEBUG_POSTFIX OFF CACHE BOOL "" FORCE)
    # set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
    target_link_libraries(${PROJECT_NAME} assimp::assimp)
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Darwin")
endif()

if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/resources ${CMAKE_CURRENT_BINARY_DIR}/resources)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_SOURCE_DIR}/assets/Guts/anim ${CMAKE_SOURCE_DIR}/resources)
if (MSVC)
    message(STATUS ">> Global /Od (no optimization) build mode enabled")

    add_compile_options(
        /Od            # disable all optimizations
        /Ob0            # disable inlining
        /Oy-            # keep frame pointer for better stack traces
        /Zo             # enhanced debug line info
        /Zi             # full PDB symbols
        /RTC1           # runtime checks (stack, uninit vars)
        /Zc:strictStrings
        /d2SSAOptimizer-  # disable late SSA optimizer (keeps order stable)
        /guard:cf-        # disable control flow guard
    )

    add_link_options(
        /DEBUG
        /INCREMENTAL:NO  # required for clean debugging
    )
endif()

