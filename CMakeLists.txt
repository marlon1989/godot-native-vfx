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

# cJSON de terceiros: sem os warnings estritos do projeto.
add_library(cjson STATIC third_party/cJSON/cJSON.c)
target_include_directories(cjson PUBLIC third_party/cJSON)

add_library(vfxcore STATIC src/vfx.c src/vfx_json.c src/vfx_particles.c src/vfx_params.c src/vfx_shader.c)
target_include_directories(vfxcore PUBLIC src)
target_link_libraries(vfxcore PUBLIC raylib cjson)
target_compile_options(vfxcore PRIVATE ${VFX_WARNINGS})

add_executable(vfx src/main.c)
target_link_libraries(vfx PRIVATE stage vfxcore)
target_compile_options(vfx PRIVATE ${VFX_WARNINGS})

if(EMSCRIPTEN)
    # O raylib exporta só ccall, depois das nossas opções, e o último -sEXPORTED_RUNTIME_METHODS vence.
    get_target_property(raylib_opts raylib INTERFACE_LINK_OPTIONS)
    if(raylib_opts)
        list(FILTER raylib_opts EXCLUDE REGEX "EXPORTED_RUNTIME_METHODS")
        set_property(TARGET raylib PROPERTY INTERFACE_LINK_OPTIONS ${raylib_opts})
    endif()
    set_target_properties(vfx PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(vfx PRIVATE
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        --preload-file ${CMAKE_SOURCE_DIR}/sprites@/sprites
        "-sEXPORTED_FUNCTIONS=_main,_vfx_load_json,_vfx_last_error,_vfx_play,_vfx_seek,_vfx_set_param,_vfx_set_uniform,_vfx_load_shader,_vfx_shader_uniforms_json,_vfx_schema_json,_vfx_capture_strip,_vfx_strip_png"
        "-sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString,HEAPU8"
        -sALLOW_MEMORY_GROWTH=1)
    configure_file(web/painel.js ${CMAKE_BINARY_DIR}/painel.js COPYONLY)
    set_property(TARGET vfx APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
    return()
endif()

enable_testing()
add_executable(test_sprite tests/test_sprite.c)
target_link_libraries(test_sprite PRIVATE stage)
target_compile_options(test_sprite PRIVATE ${VFX_WARNINGS})
add_test(NAME sprite_desenhado COMMAND test_sprite WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(sprite_desenhado PROPERTIES SKIP_RETURN_CODE 77)

foreach(t vfx_json flipbook flash loop rng curve particles set_param strip particle_draw shader_meta shader_header shader)
    add_executable(test_${t} tests/test_${t}.c)
    target_link_libraries(test_${t} PRIVATE stage vfxcore)
    target_compile_options(test_${t} PRIVATE ${VFX_WARNINGS})
    add_test(NAME ${t} COMMAND test_${t} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    set_tests_properties(${t} PROPERTIES SKIP_RETURN_CODE 77)
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME serve_watcher COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_serve.py)
