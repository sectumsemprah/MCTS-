cmake_minimum_required(VERSION 3.15)
project(ice_search LANGUAGES CXX)

add_executable(generate_positions src/generate_positions.cpp)
target_compile_features(generate_positions PRIVATE cxx_std_17)

add_executable(tree_uct_demo src/tree_uct_demo.cpp)
target_compile_features(tree_uct_demo PRIVATE cxx_std_17)

add_executable(uct_experiment experiments/benchmark.cpp)
target_compile_features(uct_experiment PRIVATE cxx_std_17)
target_include_directories(uct_experiment PRIVATE src)
add_executable(uct_memory experiments/benchmark.cpp)
target_compile_features(uct_memory PRIVATE cxx_std_17)
target_include_directories(uct_memory PRIVATE src)
target_compile_definitions(uct_memory PRIVATE TRACK_ALLOCATIONS)
if(MINGW AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(uct_memory PRIVATE -static-libstdc++)
endif()

enable_testing()
add_executable(dag_uct_test tests/dag_uct_test.cpp)
target_compile_features(dag_uct_test PRIVATE cxx_std_17)
target_include_directories(dag_uct_test PRIVATE src)
add_test(NAME dag_uct COMMAND dag_uct_test)

add_test(NAME fixed_positions COMMAND ${CMAKE_COMMAND}
    -DGENERATOR=$<TARGET_FILE:generate_positions>
    -DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/data/positions.csv
    -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/fixed_positions.cmake)
