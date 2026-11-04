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

add_library(vfxcore STATIC src/vfx.c src/vfx_3d.c src/vfx_json.c src/vfx_json3d.c src/vfx_json_glow.c src/vfx_json_layer.c src/vfx_json_mat.c src/vfx_json_space.c src/vfx_material3d.c src/vfx_particles.c src/vfx_particles3d.c src/vfx_params.c src/vfx_glow.c src/vfx_glow_src.c src/vfx_screen.c src/vfx_shader.c src/vfx_trail.c src/vfx_trail3d.c)
target_include_directories(vfxcore PUBLIC src)
target_link_libraries(vfxcore PUBLIC raylib cjson stage)
target_compile_options(vfxcore PRIVATE ${VFX_WARNINGS})

add_executable(vfx src/main.c)
target_link_libraries(vfx PRIVATE stage vfxcore)
target_compile_options(vfx PRIVATE ${VFX_WARNINGS})

if(EMSCRIPTEN)
    get_target_property(raylib_opts raylib INTERFACE_LINK_OPTIONS)
    if(raylib_opts)
        list(FILTER raylib_opts EXCLUDE REGEX "EXPORTED_RUNTIME_METHODS")
        set_property(TARGET raylib PROPERTY INTERFACE_LINK_OPTIONS ${raylib_opts})
    endif()
    set_target_properties(vfx PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(vfx PRIVATE
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        --preload-file ${CMAKE_SOURCE_DIR}/sprites@/sprites
        --exclude-file "*/.godot*"
        "SHELL:--exclude-file */sprites/testes"
        "-sEXPORTED_FUNCTIONS=_main,_vfx_load_json,_vfx_last_error,_vfx_play,_vfx_pause,_vfx_seek,_vfx_frame,_vfx_set_param,_vfx_set_uniform,_vfx_load_shader,_vfx_shader_uniforms_json,_vfx_schema_json,_vfx_capture_strip,_vfx_strip_png,_stage_set_background"
        "-sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString,HEAPU8,FS"
        -sALLOW_MEMORY_GROWTH=1)
    foreach(js efeito paradas curva gradiente timeline godot_tscn godot_prefab godot_camera godot_glow godot_import app painel)
        configure_file(web/${js}.js ${CMAKE_BINARY_DIR}/${js}.js COPYONLY)
    endforeach()
    set_property(TARGET vfx APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html)
    return()
endif()

enable_testing()

# Macro auxiliar para registrar testes C sem permitir skip mudo em desenvolvimento local
macro(add_vfx_test testname)
    add_executable(test_${testname} tests/test_${testname}.c)
    target_link_libraries(test_${testname} PRIVATE stage vfxcore)
    target_compile_options(test_${testname} PRIVATE ${VFX_WARNINGS})
    add_test(NAME ${testname} COMMAND test_${testname} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    
    # Só com VFX_ALLOW_GL_SKIP (CI sem GPU) o 77 vira skip; sem ela, o 77 é falha como qualquer exit != 0.
    if(DEFINED ENV{VFX_ALLOW_GL_SKIP})
        set_tests_properties(${testname} PROPERTIES SKIP_RETURN_CODE 77)
    endif()
endmacro()

add_executable(test_sprite tests/test_sprite.c)
target_link_libraries(test_sprite PRIVATE stage)
target_compile_options(test_sprite PRIVATE ${VFX_WARNINGS})
add_test(NAME sprite_desenhado COMMAND test_sprite WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

foreach(t vfx_json vfx_json3d gradient2d material3d flipbook flash loop rng curve particles particles3d set_param strip particle_draw shader_meta shader_header shader pause stage_bg trail trail_draw screen draw3d motion3d trail3d draw_trail3d glow hdr hdr_dissolve layer_end layer_end_draw layers32 follow3d baseline6g glow_levels glow_godot linear_parse linear_hdr linear_post linear_color godot_ref)
    add_vfx_test(${t})
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME serve_watcher COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_serve.py)
add_test(NAME check_rules COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_check_rules.py)

# Auxiliar dos testes JS: o parser C real valida o que a página gera.
add_executable(parse_check tests/parse_check.c)
target_link_libraries(parse_check PRIVATE vfxcore)
target_compile_options(parse_check PRIVATE ${VFX_WARNINGS})

foreach(e impacto aura projetil)
    add_test(NAME efeito_${e} COMMAND parse_check ${CMAKE_SOURCE_DIR}/vfx/${e}.json)
endforeach()

find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
    # Cada arquivo JS vira um teste isolado no CTest para diagnóstico cirúrgico por agentes
    set(JS_TEST_FILES test_editores.js test_web.js test_editor.js test_godot_import.js test_godot_shaders.js test_godot_arquivos.js test_godot_motion.js test_godot_glow.js test_godot_prefab.js test_godot_quadros.js test_godot_linear.js test_low_c.js test_regen_fixtures.js)
    foreach(js_test ${JS_TEST_FILES})
        get_filename_component(test_name ${js_test} NAME_WE)
        add_test(NAME js_${test_name} COMMAND ${NODE_EXECUTABLE} --test tests/${js_test} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
        set_tests_properties(js_${test_name} PROPERTIES ENVIRONMENT "VFX_PARSE_CHECK=$<TARGET_FILE:parse_check>")
    endforeach()
elseif(DEFINED ENV{VFX_ALLOW_SKIP})
    message(WARNING "node não encontrado e VFX_ALLOW_SKIP definido: os testes JS não foram registrados")
else()
    message(FATAL_ERROR "node não encontrado: os testes JS são obrigatórios (defina VFX_ALLOW_SKIP=1 só em CI sem Node)")
endif()