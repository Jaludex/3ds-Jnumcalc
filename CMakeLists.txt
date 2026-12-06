cmake_minimum_required(VERSION 3.21)

project(3ds-Jnumcalc VERSION 0.1.0 LANGUAGES CXX)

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
)
target_include_directories(jnumcalc_app PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
target_link_libraries(jnumcalc_app PUBLIC jnumcalc_core)

# ---- Platform targets ----
if(NINTENDO_3DS)
    add_executable(3ds-Jnumcalc
        src/3ds/main.cpp
    )
    target_include_directories(3ds-Jnumcalc SYSTEM PRIVATE
        "${CTR_ROOT}/include"
    )
    target_link_libraries(3ds-Jnumcalc PRIVATE
        jnumcalc_app
        citro2d
        citro3d
    )

    ctr_generate_smdh(
        OUTPUT "3ds-Jnumcalc.smdh"
        NAME "Jnumcalc"
        DESCRIPTION "Scientific calculator & graphing suite for Nintendo 3DS"
        AUTHOR "Jaludex"
    )
    ctr_create_3dsx(3ds-Jnumcalc
        SMDH "3ds-Jnumcalc.smdh"
    )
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
