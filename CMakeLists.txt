cmake_minimum_required(VERSION 3.16)
project(algorithms_data_structures VERSION 1.0.0 LANGUAGES CXX)

option(ADS_BUILD_TESTS "Build the unit tests" ON)
option(ADS_BUILD_EXAMPLES "Build the command-line demos" ON)
option(ADS_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(ADS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")

# The library itself: headers only.
add_library(ads INTERFACE)
add_library(ads::ads ALIAS ads)
target_include_directories(ads INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(ads INTERFACE cxx_std_20)

# Warning and sanitizer flags for the targets of this repository (not exported).
add_library(ads_build_options INTERFACE)
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(ads_build_options INTERFACE -Wall -Wextra -Wpedantic)
    if(ADS_WARNINGS_AS_ERRORS)
        target_compile_options(ads_build_options INTERFACE -Werror)
    endif()
    if(ADS_SANITIZE)
        target_compile_options(ads_build_options INTERFACE
            -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -g)
        target_link_options(ads_build_options INTERFACE -fsanitize=address,undefined)
    endif()
elseif(MSVC)
    target_compile_options(ads_build_options INTERFACE /W4 /permissive-)
    if(ADS_WARNINGS_AS_ERRORS)
        target_compile_options(ads_build_options INTERFACE /WX)
    endif()
endif()

install(DIRECTORY include/ DESTINATION include)

enable_testing()

if(ADS_BUILD_TESTS)
    file(GLOB ADS_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
    add_executable(ads_tests ${ADS_TEST_SOURCES})
    target_link_libraries(ads_tests PRIVATE ads::ads ads_build_options)
    add_test(NAME unit_tests COMMAND ads_tests)
endif()

if(ADS_BUILD_EXAMPLES)
    set(ADS_EXAMPLES
        stack_cli queue_cli list_cli rpn_cli radix_cli graph_cli dict_cli command_generator)
    foreach(example IN LISTS ADS_EXAMPLES)
        add_executable(${example} examples/${example}.cpp)
        target_link_libraries(${example} PRIVATE ads::ads ads_build_options)
    endforeach()
    if(UNIX)
        add_test(NAME smoke_tests
                 COMMAND sh "${CMAKE_CURRENT_SOURCE_DIR}/tests/smoke.sh"
                         "${CMAKE_BINARY_DIR}/bin" "${CMAKE_EXECUTABLE_SUFFIX}")
    endif()
endif()
