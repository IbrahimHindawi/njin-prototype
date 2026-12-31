cmake_minimum_required(VERSION 3.28)
project(njin VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---------------------------
# Assimp (DLL)
# ---------------------------
set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_STATIC_LIBS OFF CACHE BOOL "" FORCE)

set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(ASSIMP_WARNINGS_AS_ERRORS OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ASSIMP_VIEW OFF CACHE BOOL "" FORCE)
set(ASSIMP_INSTALL OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT OFF CACHE BOOL "" FORCE)
set(ASSIMP_BUILD_FBX_IMPORTER ON CACHE BOOL "" FORCE)

option(ASSIMP_FORCE_BUILD_RELEASE "Build Assimp in Release mode" ON)

if(ASSIMP_FORCE_BUILD_RELEASE)
    set(CMAKE_BUILD_TYPE_BACKUP "${CMAKE_BUILD_TYPE}")
    set(CMAKE_BUILD_TYPE Release)
    add_subdirectory(extern extern_release)
    set(CMAKE_BUILD_TYPE "${CMAKE_BUILD_TYPE_BACKUP}")
else()
    add_subdirectory(extern)
endif()

# ---------------------------
# Includes
# ---------------------------
include_directories(
    src
    extern/haikal/src/meta_arena/gen
    extern/bstring/bstring
    extern/cglm/include
    extern/gl/include
)

# ---------------------------
# Sources
# ---------------------------
set(SOURCE
    src/win32_njin.c
    src/njin.c
    src/njin_globals.c
    src/gops.c
    src/sops.c
    src/phops.c
    src/shops.c
    src/strops.c
    src/primitives.c
    src/log.c

    src/string8.c
    src/string8_containers.c
    src/string8slice.c
    src/string8slice_containers.c

    extern/gl/glad.c
    extern/bstring/bstring/bstrlib.c

    # src/models/angel.c
    # src/models/box.c
    # src/models/circle.c
    # src/models/column.c
    # src/models/ground.c
    # src/models/square.c
    # src/models/wall.c
    # src/models/sprite.c
    # src/models/slash.c
    # src/models/slashf.c
    # src/models/slashp.c
    # src/models/slasht.c
    # src/models/slashu.c
)

add_executable(${PROJECT_NAME} ${SOURCE})
target_compile_definitions(njin PRIVATE UNICODE _UNICODE NOMINMAX) # _CRT_SECURE_NO_WARNINGS  
target_precompile_headers(njin PRIVATE
    <cglm/struct.h>
    <Windows.h>
    <glad/glad.h>
)
# add_definitions(-DVSYNC)
add_definitions(-DLOGTIMING)
# add_definitions(-DCOOK)
add_definitions(-DLOG)
# add_definitions(-DDEBUGRENDER)
add_definitions(-DDEBUGRENDERCALLBACK)
# add_definitions(-DMRT)dd_definitions(-DLOGTIMING)

if (CMAKE_C_COMPILER_ID STREQUAL "Clang")
    if (MSVC)
        target_compile_options(${PROJECT_NAME} PRIVATE /clang:-Wno-microsoft-enum-forward-reference)
    else()
        target_compile_options(${PROJECT_NAME} PRIVATE -Wno-microsoft-enum-forward-reference)
    endif()
endif()

## # Turn on CMake's general color support (helps some generators/tools)
## set(CMAKE_COLOR_DIAGNOSTICS ON)
## if (CMAKE_C_COMPILER_ID STREQUAL "Clang")
##     # clang or clang-cl
##     if (MSVC)
##         target_compile_options(${PROJECT_NAME} PRIVATE
##             /clang:-fcolor-diagnostics
##             /clang:-fansi-escape-codes
##         )
##     else()
##         target_compile_options(${PROJECT_NAME} PRIVATE
##             -fcolor-diagnostics
##         )
##     endif()
## elseif (MSVC)
##     # real cl.exe
##     target_compile_options(${PROJECT_NAME} PRIVATE
##         /diagnostics:caret
##         /diagnostics:color
##     )
## endif()

# ---------------------------
# Windows linking
# ---------------------------
if (WIN32)
    target_link_libraries(${PROJECT_NAME}
        opengl32.lib
        winmm.lib
        assimp::assimp
    )
endif()

# ---------------------------
# Fast MSVC Debug
# ---------------------------
if (MSVC)
    add_compile_options(
        /Zi
        /O1
        /Ob2
        /fp:fast
        /Zc:strictStrings
        /MDd
    )

    add_link_options(
        /DEBUG
        /INCREMENTAL
        /nologo
    )
endif()

# ---------------------------
# Resource copy (Solution A)
# Copies resources ONLY when they change
# ---------------------------

add_custom_command(
    OUTPUT resources.stamp
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/resources
            ${CMAKE_CURRENT_BINARY_DIR}/resources
    COMMAND ${CMAKE_COMMAND} -E touch resources.stamp
    DEPENDS ${CMAKE_SOURCE_DIR}/resources
)

add_custom_command(
    OUTPUT assimpdll.stamp
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "$<TARGET_FILE:assimp::assimp>"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>"
    COMMAND ${CMAKE_COMMAND} -E touch assimpdll.stamp
)

add_custom_target(copy_resources ALL DEPENDS resources.stamp)
add_custom_target(copy_assimp_dll ALL DEPENDS assimpdll.stamp)
