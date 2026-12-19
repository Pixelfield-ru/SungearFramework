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

target_link_libraries(
    ${PROJECT_NAME}
    PUBLIC
        sgf::core
        sgf::serialization
        sgf::shading
    PRIVATE
        zstd::libzstd
        fastgltf::fastgltf
)

install_component(
    TARGET_NAME ${PROJECT_NAME}
)
