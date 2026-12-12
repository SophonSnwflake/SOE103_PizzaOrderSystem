cmake_minimum_required(VERSION 3.20)
project(SOE103Pizza VERSION 0.2.0 LANGUAGES C)

# One build graph: Library provides reusable logic, Application owns the CLI.
function(pizza_target_settings target)
    set_target_properties(${target} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/lib")
    # Keep executable paths stable with Ninja and Visual Studio generators alike.
    foreach(config IN ITEMS Debug Release RelWithDebInfo MinSizeRel ${CMAKE_CONFIGURATION_TYPES})
        string(TOUPPER "${config}" config_upper)
        set_target_properties(${target} PROPERTIES
            "RUNTIME_OUTPUT_DIRECTORY_${config_upper}" "${CMAKE_BINARY_DIR}/bin"
            "ARCHIVE_OUTPUT_DIRECTORY_${config_upper}" "${CMAKE_BINARY_DIR}/lib")
    endforeach()
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /utf-8)
        target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

add_library(pizza_core STATIC
    Library/Business/Account/src/account.c
    Library/Business/Menu/src/menu.c
    Library/Business/Order/src/order.c
    Library/Business/Statistics/src/statistics.c
    Library/Algorithm/src/pricing.c
    Library/Common/src/defaults.c
    Library/Tools/src/utils.c
    Library/Tools/src/validation.c
    Library/Common/storage/src/storage.c)
target_include_directories(pizza_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Business/Account/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Business/Menu/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Business/Order/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Business/Statistics/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Algorithm/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Common/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Tools/inc"
    "${CMAKE_CURRENT_SOURCE_DIR}/Library/Common/storage/inc")
pizza_target_settings(pizza_core)

add_executable(pizza
    Application/src/main.c
    Application/src/account_ui.c
    Application/src/menu_ui.c
    Application/src/order_ui.c
    Application/src/statistics_ui.c)
target_include_directories(pizza PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Application/inc")
target_link_libraries(pizza PRIVATE pizza_core)
pizza_target_settings(pizza)

include(CTest)
if(BUILD_TESTING)
    # CLI coverage is required when tests are enabled; missing Python is not a pass.
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    foreach(test_name IN ITEMS modules account_menu order contracts)
        add_executable(test_${test_name} "tests/test_${test_name}.c")
        target_link_libraries(test_${test_name} PRIVATE pizza_core)
        pizza_target_settings(test_${test_name})
        # The C tests use assert(): keep assertions in Release configurations too.
        if(MSVC)
            target_compile_options(test_${test_name} PRIVATE /UNDEBUG)
        else()
            target_compile_options(test_${test_name} PRIVATE -UNDEBUG)
        endif()
        add_test(NAME ${test_name} COMMAND $<TARGET_FILE:test_${test_name}>)
        set_tests_properties(${test_name} PROPERTIES TIMEOUT 60)
    endforeach()
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py")
        message(FATAL_ERROR "BUILD_TESTING requires tests/test_cli.py; use -DBUILD_TESTING=OFF only for a build without tests.")
    endif()
    add_test(NAME cli
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli.py"
                $<TARGET_FILE:pizza>)
    set_tests_properties(cli PROPERTIES TIMEOUT 180)
endif()
