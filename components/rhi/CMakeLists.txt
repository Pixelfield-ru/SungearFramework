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
    PRIVATE
        Vulkan::Vulkan
        glfw
        glm::glm
        glad::glad
        slang::slang
    PUBLIC
        sgf::core
        sgf::platform
)

target_include_directories(
    ${PROJECT_NAME}
    PRIVATE
        ${Stb_INCLUDE_DIR}
)

install_component(
    TARGET_NAME ${PROJECT_NAME}
)
