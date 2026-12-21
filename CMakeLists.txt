cmake_minimum_required(VERSION 3.25)

if(CMAKE_HOST_WIN32 AND NOT DEFINED CMAKE_C_COMPILER AND NOT DEFINED CMAKE_TOOLCHAIN_FILE
        AND "$ENV{CC}" STREQUAL "" AND "$ENV{CMAKE_TOOLCHAIN_FILE}" STREQUAL ""
        AND EXISTS "C:/raylib/w64devkit/bin/gcc.exe")
    set(CMAKE_C_COMPILER "C:/raylib/w64devkit/bin/gcc.exe" CACHE FILEPATH "Compilador C do desktop")
endif()
project(godot_vfx C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(vfx_raylib_default "$ENV{VFX_RAYLIB_SOURCE_DIR}")
if(vfx_raylib_default STREQUAL "" AND CMAKE_HOST_WIN32 AND EXISTS "C:/raylib/raylib/CMakeLists.txt")
    set(vfx_raylib_default "C:/raylib/raylib")
endif()
set(RAYLIB_SOURCE_DIR "${vfx_raylib_default}" CACHE PATH "Pasta local opcional com fontes do raylib 6.2")
option(VFX_FETCH_RAYLIB "Baixar raylib 6.2 via FetchContent quando RAYLIB_SOURCE_DIR nao estiver definido" ON)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    set(PLATFORM "Web" CACHE STRING "" FORCE)
    set(OPENGL_VERSION "ES 3.0" CACHE STRING "" FORCE)
endif()
if(NOT RAYLIB_SOURCE_DIR STREQUAL "")
    if(NOT EXISTS "${RAYLIB_SOURCE_DIR}/CMakeLists.txt")
        message(FATAL_ERROR "RAYLIB_SOURCE_DIR invalido: '${RAYLIB_SOURCE_DIR}' nao contem CMakeLists.txt")
    endif()
    add_subdirectory("${RAYLIB_SOURCE_DIR}" raylib EXCLUDE_FROM_ALL)
elseif(VFX_FETCH_RAYLIB)
    include(FetchContent)
    FetchContent_Declare(
        raylib
        URL "https://github.com/raysan5/raylib/archive/02566453880e06bec97f5b8160fa6fe1e98397ca.tar.gz"
        URL_HASH "SHA256=46d2b8ab1960480d197d84e6d01620c1d920603c2970169c8964d5e6f7a1085a"
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(raylib)
else()
    message(FATAL_ERROR "Informe VFX_RAYLIB_SOURCE_DIR, -DRAYLIB_SOURCE_DIR=... ou habilite VFX_FETCH_RAYLIB=ON")
endif()

set(VFX_WARNINGS -Wall -Wextra -Werror)

add_library(stage STATIC src/stage.c)
target_include_directories(stage PUBLIC src)
target_link_libraries(stage PUBLIC raylib)
target_compile_options(stage PRIVATE ${VFX_WARNINGS})

# cJSON de terceiros: sem os warnings estritos do projeto.
add_library(cjson STATIC third_party/cJSON/cJSON.c)
target_include_directories(cjson PUBLIC third_party/cJSON)

add_library(vfxcore STATIC src/vfx.c src/vfx_3d.c src/vfx_json.c src/vfx_json3d.c src/vfx_json_curve.c src/vfx_json_glow.c src/vfx_json_layer.c src/vfx_json_mat.c src/vfx_json_space.c src/vfx_json_trail.c src/vfx_material3d.c src/vfx_particles.c src/vfx_particles3d.c src/vfx_params.c src/vfx_glow.c src/vfx_glow_src.c src/vfx_screen.c src/vfx_shader.c src/vfx_trail.c src/vfx_trail3d.c)
target_include_directories(vfxcore PUBLIC src)
target_link_libraries(vfxcore PUBLIC raylib cjson stage)
target_sources(vfxcore PRIVATE src/vfx_camera.c src/vfx_noise3d.c src/vfx_tex3d.c src/vfx_texture_linear.c)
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
    add_executable(vfx_demo src/main.c)
    target_link_libraries(vfx_demo PRIVATE stage vfxcore)
    target_compile_options(vfx_demo PRIVATE ${VFX_WARNINGS})
    set_target_properties(vfx_demo PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/public")
    set_target_properties(vfx vfx_demo PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    add_library(web_options INTERFACE)
    target_link_libraries(vfx PRIVATE web_options)
    target_link_libraries(vfx_demo PRIVATE web_options)
    target_link_options(web_options INTERFACE
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        "-sEXPORTED_FUNCTIONS=_main,_vfx_preview_size,_vfx_load_json,_vfx_last_error,_vfx_play,_vfx_pause,_vfx_seek,_vfx_frame,_vfx_set_param,_vfx_set_uniform,_vfx_load_shader,_vfx_shader_missing,_vfx_shader_uniforms_json,_vfx_schema_json,_vfx_capture_strip,_vfx_capture_frames,_vfx_strip_png,_stage_set_background,_stage_set_target,_vfx_view_camera_pos,_vfx_view_camera_target,_vfx_view_camera_reset"
        "-sEXPORTED_RUNTIME_METHODS=ccall,UTF8ToString,HEAPU8,FS"
        -sALLOW_MEMORY_GROWTH=1)
    # Todo web/*.js vai para o build; tests/test_exports.py exige que o shell.html carregue cada um.
    file(GLOB WEB_JS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/web/*.js)
    foreach(js ${WEB_JS})
        get_filename_component(nome ${js} NAME)
        configure_file(${js} ${CMAKE_BINARY_DIR}/${nome} COPYONLY)
    endforeach()
    # build/web não guarda .js velho: some o que não está em web/, menos o index.js do Emscripten.
    file(GLOB BUILD_JS ${CMAKE_BINARY_DIR}/*.js)
    list(FILTER BUILD_JS EXCLUDE REGEX "/index\\.js$")
    foreach(js ${BUILD_JS})
        get_filename_component(nome ${js} NAME)
        if(NOT EXISTS ${CMAKE_SOURCE_DIR}/web/${nome})
            file(REMOVE ${js})
        endif()
    endforeach()
    target_link_options(vfx PRIVATE --preload-file ${CMAKE_SOURCE_DIR}/sprites@/sprites
        --exclude-file "*/.godot*" "SHELL:--exclude-file */sprites/testes")
    file(GLOB DEMO_ASSETS CONFIGURE_DEPENDS
        ${CMAKE_SOURCE_DIR}/sprites/presets/*.png
        ${CMAKE_SOURCE_DIR}/sprites/presets/*.obj)
    foreach(sprite fx_teste manequim teste)
        list(APPEND DEMO_ASSETS ${CMAKE_SOURCE_DIR}/sprites/${sprite}.png)
    endforeach()
    set(demo_preload "")
    foreach(asset IN LISTS DEMO_ASSETS)
        file(RELATIVE_PATH rel "${CMAKE_SOURCE_DIR}" "${asset}")
        string(APPEND demo_preload "--preload-file \"${asset}@/${rel}\"\n")
    endforeach()
    file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/demo_assets.rsp" CONTENT "${demo_preload}")
    target_link_options(vfx_demo PRIVATE "@${CMAKE_BINARY_DIR}/demo_assets.rsp")
    set_property(TARGET vfx_demo APPEND PROPERTY LINK_DEPENDS "${CMAKE_BINARY_DIR}/demo_assets.rsp")
    set_property(TARGET vfx vfx_demo APPEND PROPERTY LINK_DEPENDS ${CMAKE_SOURCE_DIR}/web/shell.html ${DEMO_ASSETS})
    # Paridade desktop × wasm: o parse_check do preset desktop é o oráculo (o portão roda desktop antes de web).
    enable_testing()
    find_program(NODE_EXECUTABLE node REQUIRED)
    add_test(NAME wasm_paridade COMMAND ${NODE_EXECUTABLE} --test tests/wasm_paridade.js
             WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    set_tests_properties(wasm_paridade PROPERTIES ENVIRONMENT
        "VFX_WASM_DIR=${CMAKE_BINARY_DIR};VFX_PARSE_CHECK=${CMAKE_SOURCE_DIR}/build/desktop/parse_check${CMAKE_HOST_EXECUTABLE_SUFFIX}")
    add_test(NAME wasm_estresse COMMAND ${NODE_EXECUTABLE} --test tests/test_wasm_estresse.js
             WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
    set_tests_properties(wasm_estresse PROPERTIES ENVIRONMENT
        "VFX_WASM_DIR=${CMAKE_BINARY_DIR};VFX_PARSE_CHECK=${CMAKE_SOURCE_DIR}/build/desktop/parse_check${CMAKE_HOST_EXECUTABLE_SUFFIX}")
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
    if("$ENV{VFX_ALLOW_GL_SKIP}" STREQUAL "1")
        set_tests_properties(${testname} PROPERTIES SKIP_RETURN_CODE 77)
    endif()
endmacro()

add_executable(test_sprite tests/test_sprite.c)
target_link_libraries(test_sprite PRIVATE vfxcore)
target_compile_options(test_sprite PRIVATE ${VFX_WARNINGS})
add_test(NAME sprite_desenhado COMMAND test_sprite WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

add_executable(test_reload tests/test_reload.c)
target_link_libraries(test_reload PRIVATE stage vfxcore)
target_compile_options(test_reload PRIVATE ${VFX_WARNINGS})
add_test(NAME reload_curto COMMAND test_reload --antes 5 WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME reload_longo COMMAND test_reload --antes 30 WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
if("$ENV{VFX_ALLOW_GL_SKIP}" STREQUAL "1")
    set_tests_properties(reload_curto reload_longo PROPERTIES SKIP_RETURN_CODE 77)
endif()

# Todo tests/test_*.c entra no portão sem lista à mão (test_sprite e test_reload têm registro próprio acima).
file(GLOB VFX_C_TESTS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/test_*.c)
list(REMOVE_ITEM VFX_C_TESTS ${CMAKE_SOURCE_DIR}/tests/test_sprite.c ${CMAKE_SOURCE_DIR}/tests/test_reload.c)
foreach(c_test ${VFX_C_TESTS})
    get_filename_component(t ${c_test} NAME_WE)
    string(REGEX REPLACE "^test_" "" t ${t})
    add_vfx_test(${t})
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME serve_watcher COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_serve.py)
add_test(NAME check_rules COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_check_rules.py)
add_test(NAME repository_rules COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tools/check_rules.py)
add_test(NAME exports COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_exports.py)
add_test(NAME piloto_impacto_zip COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_piloto_impacto.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME verify_stop COMMAND ${Python3_EXECUTABLE} -m unittest discover -s tests -p test_verify_stop.py
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME git_check COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_git_check.py)
add_test(NAME comparar_aoe COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_comparar_aoe.py)
add_test(NAME comparar_projectile COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_comparar_projectile.py)
add_test(NAME projectile_impact_late COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_projectile_impact_late.py)
add_test(NAME comparar_projectile_impact_late COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_comparar_projectile_impact_late.py)
add_test(NAME comparar_sparks COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_comparar_sparks.py)
add_test(NAME comparar_fogos COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_comparar_fogos.py)

# Harness do oráculo Godot (MF1): grava os quadros do AoE01 para tools/godot_ref/comparar_aoe.py. Não é teste.
add_executable(dump_aoe tools/godot_ref/dump_aoe.c)
target_include_directories(dump_aoe PRIVATE tests)
target_link_libraries(dump_aoe PRIVATE stage vfxcore)
target_compile_options(dump_aoe PRIVATE ${VFX_WARNINGS})

# Diagnostico S4: areas dos quatro prefabs Projectile para comparar com capturas Godot.
add_executable(medir_projectile_runtime tools/godot_ref/medir_projectile_runtime.c)
target_include_directories(medir_projectile_runtime PRIVATE tests)
target_link_libraries(medir_projectile_runtime PRIVATE stage vfxcore)
target_compile_options(medir_projectile_runtime PRIVATE ${VFX_WARNINGS})

# Envelope tardio dos dois impactos Projectile nas 144 seeds canonicas.
add_executable(medir_projectile_impact_late_runtime tools/godot_ref/medir_projectile_impact_late_runtime.c)
target_include_directories(medir_projectile_impact_late_runtime PRIVATE tests)
target_link_libraries(medir_projectile_impact_late_runtime PRIVATE stage vfxcore)
target_compile_options(medir_projectile_impact_late_runtime PRIVATE ${VFX_WARNINGS})

# Diagnostico S3: areas das duas camadas de VFX_Sparks para comparar com capturas Godot.
add_executable(medir_sparks_runtime tools/godot_ref/medir_sparks_runtime.c)
target_include_directories(medir_sparks_runtime PRIVATE tests)
target_link_libraries(medir_sparks_runtime PRIVATE stage vfxcore)
target_compile_options(medir_sparks_runtime PRIVATE ${VFX_WARNINGS})

# Paridade de exportação (Fogos de Artifício 3D): métricas do runtime contra Godot 4.7.2.
add_executable(medir_fogos_runtime tools/godot_ref/medir_fogos_runtime.c)
target_include_directories(medir_fogos_runtime PRIVATE tests)
target_link_libraries(medir_fogos_runtime PRIVATE stage vfxcore)
target_compile_options(medir_fogos_runtime PRIVATE ${VFX_WARNINGS})

# Paridade Godot no portão: cada medidor roda nas seeds canônicas e o comparador decide o exit.
add_test(NAME run_paridade COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/test_run_paridade.py)
add_test(NAME paridade_sparks COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_paridade.py $<TARGET_FILE:medir_sparks_runtime> 1 144 ${CMAKE_SOURCE_DIR}/tools/godot_ref/comparar_sparks.py ${CMAKE_SOURCE_DIR}/tests/fixtures/godot_ref/sparks.json WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME paridade_projectile COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_paridade.py $<TARGET_FILE:medir_projectile_runtime> 1 96 ${CMAKE_SOURCE_DIR}/tools/godot_ref/comparar_projectile.py ${CMAKE_SOURCE_DIR}/tests/fixtures/godot_ref/projectile.json WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME paridade_projectile_impact_late COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_paridade.py $<TARGET_FILE:medir_projectile_impact_late_runtime> 1 144 ${CMAKE_SOURCE_DIR}/tools/godot_ref/comparar_projectile_impact_late.py ${CMAKE_SOURCE_DIR}/tests/fixtures/godot_ref/projectile_impact_late.json WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME paridade_fogos COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/run_paridade.py $<TARGET_FILE:medir_fogos_runtime> 1 24 ${CMAKE_SOURCE_DIR}/tools/godot_ref/comparar_fogos.py ${CMAKE_SOURCE_DIR}/tests/fixtures/godot_ref/fogos_artificio_3d.json WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

# Auxiliar dos testes JS: o parser C real valida o que a página gera.
add_executable(parse_check tests/parse_check.c)
target_link_libraries(parse_check PRIVATE vfxcore)
target_compile_options(parse_check PRIVATE ${VFX_WARNINGS})

file(GLOB VFX_EFEITOS CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/vfx/*.json)
foreach(efeito ${VFX_EFEITOS})
    get_filename_component(e ${efeito} NAME_WE)
    add_test(NAME efeito_${e} COMMAND parse_check ${efeito})
endforeach()

find_program(NODE_EXECUTABLE node)
if(NODE_EXECUTABLE)
    # Cada arquivo JS vira um teste isolado no CTest para diagnóstico cirúrgico por agentes
    file(GLOB JS_TEST_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/test_*.js)
    list(REMOVE_ITEM JS_TEST_FILES ${CMAKE_SOURCE_DIR}/tests/test_wasm_estresse.js)
    foreach(js_test ${JS_TEST_FILES})
        get_filename_component(test_name ${js_test} NAME_WE)
        add_test(NAME js_${test_name} COMMAND ${NODE_EXECUTABLE} --test ${js_test} WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
        set_tests_properties(js_${test_name} PROPERTIES ENVIRONMENT "VFX_PARSE_CHECK=$<TARGET_FILE:parse_check>")
    endforeach()
elseif("$ENV{VFX_ALLOW_SKIP}" STREQUAL "1")
    message(WARNING "node não encontrado e VFX_ALLOW_SKIP definido: os testes JS não foram registrados")
else()
    message(FATAL_ERROR "node não encontrado: os testes JS são obrigatórios (defina VFX_ALLOW_SKIP=1 só em CI sem Node)")
endif()

set_tests_properties(reload_longo PROPERTIES COST 120)
set_tests_properties(paridade_projectile_impact_late PROPERTIES COST 100)
set_tests_properties(paridade_projectile PROPERTIES COST 75)
set_tests_properties(baseline6g PROPERTIES COST 65)
set_tests_properties(reload_curto PROPERTIES COST 55)
set_tests_properties(comparar_aoe PROPERTIES COST 52)
set_tests_properties(paridade_sparks PROPERTIES COST 42)
set_tests_properties(glow godot_ref PROPERTIES COST 40)
set_tests_properties(godot_faiscas run_paridade PROPERTIES COST 32)
