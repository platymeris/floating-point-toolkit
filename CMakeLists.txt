cmake_minimum_required(VERSION 3.20)
project(floating_point_toolkit LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_executable(floating_point_toolkit
    main.c
    return_codes.h
)

target_link_libraries(floating_point_toolkit PRIVATE m)

enable_testing()
add_test(NAME print_float_one COMMAND floating_point_toolkit f 0 0x3f800000)
set_tests_properties(print_float_one PROPERTIES PASS_REGULAR_EXPRESSION "0x1.000000p\\+0")

add_test(NAME print_half_one COMMAND floating_point_toolkit h 0 0x3c00)
set_tests_properties(print_half_one PROPERTIES PASS_REGULAR_EXPRESSION "0x1.000p\\+0")

add_test(NAME multiply_half COMMAND floating_point_toolkit h 0 0x4000 "*" 0x4000)
