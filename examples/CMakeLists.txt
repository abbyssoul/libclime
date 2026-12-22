# Build examples

add_executable(cli_single EXCLUDE_FROM_ALL cli_single.cpp)
target_link_libraries(cli_single PRIVATE ${PROJECT_NAME})

add_executable(cli_multi EXCLUDE_FROM_ALL cli_multi.cpp)
target_link_libraries(cli_multi PRIVATE ${PROJECT_NAME})

add_executable(cli_multivalue EXCLUDE_FROM_ALL cli_multivalue.cpp)
target_link_libraries(cli_multivalue PRIVATE ${PROJECT_NAME})

add_custom_target(examples
    DEPENDS cli_single cli_multi cli_multivalue)
