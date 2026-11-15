cmake_minimum_required(VERSION 3.16)
project(mydsp LANGUAGES C)

add_library(dsp-common STATIC src/options.c src/network.c src/protocol.c)
target_include_directories(dsp-common PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
add_executable(dsp-server src/server.c)
add_executable(dsp-cli src/cli.c)

foreach(target IN ITEMS dsp-common dsp-server dsp-cli)
    target_compile_features(${target} PRIVATE c_std_11)
    set_target_properties(${target} PROPERTIES C_EXTENSIONS OFF)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

foreach(target IN ITEMS dsp-server dsp-cli)
    target_link_libraries(${target} PRIVATE dsp-common)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:${target}>" "${CMAKE_SOURCE_DIR}/${target}"
        BYPRODUCTS "${CMAKE_SOURCE_DIR}/${target}"
        VERBATIM)
endforeach()

include(CTest)
if(BUILD_TESTING)
    find_program(TCLSH_EXECUTABLE NAMES tclsh)
    if(NOT TCLSH_EXECUTABLE)
        message(FATAL_ERROR "Tcl is required for tests; install Tcl or set BUILD_TESTING=OFF")
    endif()
    add_test(NAME dsp-server_integration
        COMMAND "${TCLSH_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/server_integration.tcl" "$<TARGET_FILE:dsp-server>")
    add_test(NAME dsp-cli_integration
        COMMAND "${TCLSH_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_integration.tcl" "$<TARGET_FILE:dsp-cli>" "$<TARGET_FILE:dsp-server>")
    add_test(NAME dsp-port_integration
        COMMAND "${TCLSH_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/port_integration.tcl" "$<TARGET_FILE:dsp-cli>" "$<TARGET_FILE:dsp-server>")
    add_executable(dsp-protocol-driver tests/protocol_driver.c)
    target_link_libraries(dsp-protocol-driver PRIVATE dsp-common)
    target_compile_features(dsp-protocol-driver PRIVATE c_std_11)
    set_target_properties(dsp-protocol-driver PROPERTIES C_EXTENSIONS OFF)
    target_compile_options(dsp-protocol-driver PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME dsp-protocol_integration
        COMMAND "${TCLSH_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/protocol_integration.tcl" "$<TARGET_FILE:dsp-protocol-driver>")
    set_tests_properties(dsp-server_integration dsp-cli_integration dsp-port_integration dsp-protocol_integration PROPERTIES TIMEOUT 15)
endif()
