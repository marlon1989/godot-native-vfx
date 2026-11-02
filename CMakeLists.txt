cmake_minimum_required(VERSION 3.25)
project(godot_vfx C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(RAYLIB_SOURCE_DIR "C:/raylib/raylib" CACHE PATH "Fonte do raylib 6.2")
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    set(PLATFORM "Web" CACHE STRING "" FORCE)
    set(OPENGL_VERSION "ES 3.0" CACHE STRING "" FORCE)
endif()
add_subdirectory(${RAYLIB_SOURCE_DIR} raylib EXCLUDE_FROM_ALL)

set(VFX_WARNINGS -Wall -Wextra -Werror)

add_library(stage STATIC src/stage.c)
target_include_directories(stage PUBLIC src)
target_link_libraries(stage PUBLIC raylib)
target_compile_options(stage PRIVATE ${VFX_WARNINGS})

add_executable(vfx src/main.c)
target_link_libraries(vfx PRIVATE stage)
target_compile_options(vfx PRIVATE ${VFX_WARNINGS})

if(EMSCRIPTEN)
    set_target_properties(vfx PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(vfx PRIVATE
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        --preload-file ${CMAKE_SOURCE_DIR}/sprites@/sprites)
    set_property(TARGET vfx APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
    return()
endif()

enable_testing()
add_executable(test_sprite tests/test_sprite.c)
target_link_libraries(test_sprite PRIVATE stage)
target_compile_options(test_sprite PRIVATE ${VFX_WARNINGS})
add_test(NAME sprite_desenhado COMMAND test_sprite WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(sprite_desenhado PROPERTIES SKIP_RETURN_CODE 77)
