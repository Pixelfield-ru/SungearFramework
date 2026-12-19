get_filename_component(
    PROJECT_NAME_TEMP
    ${CMAKE_CURRENT_SOURCE_DIR}
    NAME
)

project(
    ${PROJECT_NAME_TEMP}
    VERSION 1.0
    LANGUAGES CXX
)

add_library(
    ${PROJECT_NAME} STATIC
)

add_library(
    ${LIBRARY_NAMESPACE}::${PROJECT_NAME}
    ALIAS ${PROJECT_NAME}
)

sgf_add_sources(${PROJECT_NAME})

handle_version()

target_include_directories(
    ${PROJECT_NAME}
    PUBLIC
        $<INSTALL_INTERFACE:include>)

target_link_libraries(
    ${PROJECT_NAME}
    PUBLIC
        Boost::asio
)

install_component(
    TARGET_NAME ${PROJECT_NAME}
)

install(
    DIRECTORY include/
    DESTINATION include
    COMPONENT ${PROJECT_NAME})
