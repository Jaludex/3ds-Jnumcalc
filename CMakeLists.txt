cmake_minimum_required(VERSION 3.21)

project(3ds-Jnumcalc VERSION 1.1.0 LANGUAGES CXX)

option(JNUMCALC_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer on host builds" OFF)

# ---- Compiler flags ----
add_library(jnumcalc_warnings INTERFACE)
target_compile_features(jnumcalc_warnings INTERFACE cxx_std_20)
target_compile_options(jnumcalc_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -fno-exceptions
    -fno-rtti
)

if(NOT NINTENDO_3DS AND JNUMCALC_SANITIZERS)
    target_compile_options(jnumcalc_warnings INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_link_options(jnumcalc_warnings INTERFACE -fsanitize=address,undefined)
endif()

# ---- Portable numeric core ----
add_library(jnumcalc_core STATIC
    src/core/eval.cpp
    src/core/roots.cpp
    src/core/interp.cpp
    src/core/calculus.cpp
    src/core/linalg.cpp
    src/core/ode.cpp
)
target_include_directories(jnumcalc_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(jnumcalc_core PUBLIC jnumcalc_warnings)

# ---- Portable application logic ----
add_library(jnumcalc_app STATIC
    src/app/calculator.cpp
    src/app/grapher.cpp
    src/app/grapher3d.cpp
)
target_include_directories(jnumcalc_app PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(jnumcalc_app PUBLIC jnumcalc_core)
target_compile_definitions(jnumcalc_app PUBLIC
    JNUMCALC_VERSION="${PROJECT_VERSION}"
)

# ---- Platform targets ----
if(NINTENDO_3DS)
    enable_language(ASM)

    ctr_add_shader_library(surface3d
        shaders/surface3d.v.pica
    )
    dkp_add_embedded_binary_library(jnumcalc_shaders surface3d)

    add_executable(3ds-Jnumcalc
        src/3ds/main.cpp
        src/3ds/ui_common.cpp
        src/3ds/renderer3d.cpp
        src/3ds/screen_calc.cpp
        src/3ds/screen_graph2d.cpp
        src/3ds/screen_graph3d.cpp
        src/3ds/screen_numerics.cpp
        src/3ds/screen_help.cpp
    )
    target_include_directories(3ds-Jnumcalc SYSTEM PRIVATE
        "${CTR_ROOT}/include"
    )
    target_link_libraries(3ds-Jnumcalc PRIVATE
        jnumcalc_app
        jnumcalc_shaders
        citro2d
        citro3d
    )

    ctr_generate_smdh(
        OUTPUT "3ds-Jnumcalc.smdh"
        NAME "Jnumcalc"
        DESCRIPTION "Scientific calculator & graphing suite for Nintendo 3DS"
        AUTHOR "Jaludex"
        ICON "${CMAKE_CURRENT_SOURCE_DIR}/assets/icon.png"
    )
    ctr_create_3dsx(3ds-Jnumcalc
        SMDH "3ds-Jnumcalc.smdh"
    )

    find_program(BANNERTOOL_EXE NAMES bannertool)
    find_program(MAKEROM_EXE NAMES makerom)
    if(BANNERTOOL_EXE AND MAKEROM_EXE)
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.bnr"
            COMMAND "${BANNERTOOL_EXE}" makebanner
                -i "${CMAKE_CURRENT_SOURCE_DIR}/assets/banner.png"
                -a "${CMAKE_CURRENT_SOURCE_DIR}/assets/banner.wav"
                -o "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.bnr"
            DEPENDS
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/banner.png"
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/banner.wav"
            COMMENT "Building 3DS banner"
            VERBATIM
        )
        add_custom_command(
            OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.cia"
            COMMAND "${MAKEROM_EXE}" -f cia
                -o "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.cia"
                -elf "$<TARGET_FILE:3ds-Jnumcalc>"
                -rsf "${CMAKE_CURRENT_SOURCE_DIR}/meta/cia.rsf"
                -banner "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.bnr"
                -icon "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.smdh"
                -desc app:4
                -exefslogo
                -target t
            DEPENDS
                3ds-Jnumcalc
                "${CMAKE_CURRENT_SOURCE_DIR}/meta/cia.rsf"
                "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.bnr"
                "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.smdh"
            COMMENT "Building 3DS CIA package"
            VERBATIM
        )
        add_custom_target(3ds-Jnumcalc_cia ALL
            DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/3ds-Jnumcalc.cia"
        )
    else()
        message(STATUS "makerom/bannertool not found: skipping .cia target (building .3dsx only)")
    endif()
else()
    enable_testing()

    add_executable(test_core
        tests/test_core.cpp
    )
    target_link_libraries(test_core PRIVATE jnumcalc_core)
    add_test(NAME core COMMAND test_core)

    add_executable(test_calculator
        tests/test_calculator.cpp
    )
    target_link_libraries(test_calculator PRIVATE jnumcalc_app)
    add_test(NAME calculator COMMAND test_calculator)

    add_executable(test_grapher
        tests/test_grapher.cpp
    )
    target_link_libraries(test_grapher PRIVATE jnumcalc_app)
    add_test(NAME grapher COMMAND test_grapher)

    add_executable(test_grapher3d
        tests/test_grapher3d.cpp
    )
    target_link_libraries(test_grapher3d PRIVATE jnumcalc_app)
    add_test(NAME grapher3d COMMAND test_grapher3d)

    add_executable(test_roots
        tests/test_roots.cpp
    )
    target_link_libraries(test_roots PRIVATE jnumcalc_core)
    add_test(NAME roots COMMAND test_roots)

    add_executable(test_interp
        tests/test_interp.cpp
    )
    target_link_libraries(test_interp PRIVATE jnumcalc_core)
    add_test(NAME interp COMMAND test_interp)

    add_executable(test_calculus
        tests/test_calculus.cpp
    )
    target_link_libraries(test_calculus PRIVATE jnumcalc_core)
    add_test(NAME calculus COMMAND test_calculus)

    add_executable(test_linalg
        tests/test_linalg.cpp
    )
    target_link_libraries(test_linalg PRIVATE jnumcalc_core)
    add_test(NAME linalg COMMAND test_linalg)

    add_executable(test_ode
        tests/test_ode.cpp
    )
    target_link_libraries(test_ode PRIVATE jnumcalc_core)
    add_test(NAME ode COMMAND test_ode)
endif()
