set(SOURCE_FILES
    errorCategory.cpp
    arguments.cpp
    helpPrinter.cpp
    parseUtils.cpp
    parser.cpp
    )

add_library(${PROJECT_NAME} ${SOURCE_FILES})
target_compile_features(${PROJECT_NAME} PUBLIC cxx_std_23)
target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
# Private headers shared between library sources (not installed).
target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(${PROJECT_NAME} PUBLIC libsolace::libsolace libtextparse::libtextparse)

set_target_properties(${PROJECT_NAME} PROPERTIES EXPORT_NAME libclime)
install(TARGETS ${PROJECT_NAME} EXPORT libclimeTargets
        PUBLIC_HEADER DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})

set(config_dir "${CMAKE_INSTALL_LIBDIR}/cmake/libclime")
install(EXPORT libclimeTargets NAMESPACE libclime:: DESTINATION "${config_dir}")
install(FILES "${PROJECT_SOURCE_DIR}/cmake/libclimeConfig.cmake" DESTINATION "${config_dir}")
