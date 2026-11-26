cmake_minimum_required(VERSION 3.15)
project(ice_search LANGUAGES CXX)

add_executable(generate_positions src/generate_positions.cpp)
target_compile_features(generate_positions PRIVATE cxx_std_17)

add_executable(tree_uct_demo src/tree_uct_demo.cpp)
target_compile_features(tree_uct_demo PRIVATE cxx_std_17)

enable_testing()
add_test(NAME fixed_positions COMMAND ${CMAKE_COMMAND}
    -DGENERATOR=$<TARGET_FILE:generate_positions>
    -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/data/positions.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixed_positions.cmake)
