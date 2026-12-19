# .cpp are implementation units. .cppm are the public module interface.
# Both live in sources/. Only the module file set is installed.
function(sgf_add_sources target)
    if(NOT TARGET "${target}")
        message(FATAL_ERROR "sgf_add_sources() target '${target}' does not exist.")
    endif()

    set(root "${CMAKE_CURRENT_SOURCE_DIR}/sources")
    if(NOT EXISTS "${root}")
        return()
    endif()

    give_files(
        VAR source_units
        DIRS "${root}"
        FILTERS "*.cpp")
    if(source_units)
        target_sources(
            "${target}"
            PRIVATE
                ${source_units})
    endif()

    give_files(
        VAR module_interfaces
        DIRS "${root}"
        FILTERS "*.cppm")
    if(module_interfaces)
        target_sources(
            "${target}"
            PUBLIC
                FILE_SET modules TYPE CXX_MODULES
                BASE_DIRS "${root}"
                FILES ${module_interfaces})
    endif()

    # The current .cpp files still include headers. This path is not installed.
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/include")
        target_include_directories(
            "${target}"
            PUBLIC
                $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
    endif()
endfunction()
