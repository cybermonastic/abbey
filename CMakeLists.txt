cmake_minimum_required(VERSION 3.25)

project(abbey VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings applied to every target in this project.
if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Library: abbey (static)
#
# Headers and sources live together under src/abbey/. Consumers include them
# as "abbey/<name>.h". List new .cc files here as they are added.
# ---------------------------------------------------------------------------
add_library(abbey STATIC
  src/abbey/abbey.cc
  src/abbey/print.cc
  src/abbey/error.cc
  src/abbey/tokens.cc
)
target_include_directories(abbey PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)

# ---------------------------------------------------------------------------
# Tests: abbey_test (command-line driver)
# ---------------------------------------------------------------------------
add_executable(abbey_test
  test/main.cc
  test/print.cc
  test/error.cc
  test/tokens.cc
)
target_link_libraries(abbey_test PRIVATE abbey)

enable_testing()
# ---------------------------------------------------------------------------
# The same executable can be registered more than once with different
# command, supplying different arguments. If the command returns 0, it
# is considered passed.
# ---------------------------------------------------------------------------

# print
add_test(NAME print_system0 COMMAND abbey_test print system0)
add_test(NAME print_system2 COMMAND abbey_test print system2)
add_test(NAME print_system_int COMMAND abbey_test print system_int)
add_test(NAME print_system_real COMMAND abbey_test print system_real)
add_test(NAME print_system_decimal COMMAND abbey_test print system_decimal)
add_test(NAME print_system_scientific COMMAND abbey_test print system_scientific)
add_test(NAME print_system_string COMMAND abbey_test print system_string)
add_test(NAME print_system_message COMMAND abbey_test print system_message)
add_test(NAME print_debug COMMAND abbey_test print debug)
add_test(NAME print_strings_load COMMAND abbey_test print strings_load)
add_test(NAME print_strings_no_count COMMAND abbey_test print strings_no_count)
add_test(NAME print_strings_bad_count COMMAND abbey_test print strings_bad_count)
add_test(NAME print_strings_bad_placeholder COMMAND abbey_test print strings_bad_placeholder)
add_test(NAME print_strings_bad_number COMMAND abbey_test print strings_bad_number)
add_test(NAME print_strings_negative_number COMMAND abbey_test print strings_negative_number)
add_test(NAME print_strings_large_number COMMAND abbey_test print strings_large_number)
add_test(NAME print_strings_duplicate_number COMMAND abbey_test print strings_duplicate_number)
add_test(NAME print_strings_validate COMMAND abbey_test print strings_validate)
add_test(NAME print_strings_fail_validate COMMAND abbey_test print strings_fail_validate)

# error
add_test(NAME error_system COMMAND abbey_test error system)
add_test(NAME error_system_with_cause COMMAND abbey_test error system_with_cause)
add_test(NAME error_user COMMAND abbey_test error user)
add_test(NAME error_user_with_cause COMMAND abbey_test error user_with_cause)
# tokens
add_test(NAME tokens_text_writer COMMAND abbey_test tokens text_writer)
add_test(NAME tokens_empty_collection COMMAND abbey_test tokens empty_collection)
add_test(NAME tokens_bad_seq COMMAND abbey_test tokens bad_seq)
add_test(NAME tokens_bad_struct COMMAND abbey_test tokens bad_struct)

add_test(NAME tokens_read COMMAND abbey_test tokens read)
add_test(NAME tokens_read_string COMMAND abbey_test tokens read_string)
add_test(NAME tokens_read_empty COMMAND abbey_test tokens read_empty)
add_test(NAME tokens_read_missing_symbol COMMAND abbey_test tokens read_missing_symbol)
add_test(NAME tokens_read_double COMMAND abbey_test tokens read_double)
add_test(NAME tokens_read_wrong_type COMMAND abbey_test tokens read_wrong_type)

add_test(NAME tokens_binary_tiny_int COMMAND abbey_test tokens binary_tiny_int)
add_test(NAME tokens_binary_short_int COMMAND abbey_test tokens binary_short_int)
add_test(NAME tokens_binary_long_int COMMAND abbey_test tokens binary_long_int)
add_test(NAME tokens_binary_double COMMAND abbey_test tokens binary_double)
add_test(NAME tokens_binary_string COMMAND abbey_test tokens binary_string)
add_test(NAME tokens_binary_enum COMMAND abbey_test tokens binary_enum)
add_test(NAME tokens_binary_sequence COMMAND abbey_test tokens binary_sequence)
add_test(NAME tokens_binary_sequence_no_size COMMAND abbey_test tokens binary_sequence_no_size)
add_test(NAME tokens_binary_struct COMMAND abbey_test tokens binary_struct)
