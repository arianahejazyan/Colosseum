cmake_minimum_required(VERSION 3.16)
project(Colosseum LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# === VERSION ===
find_package(Git QUIET)
if(GIT_FOUND AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/.git)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} describe --tags --always --dirty
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE COLOSSEUM_VERSION
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET
    )
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
        ${CMAKE_CURRENT_SOURCE_DIR}/.git/HEAD
        ${CMAKE_CURRENT_SOURCE_DIR}/.git/index
    )
endif()
if(NOT COLOSSEUM_VERSION)
    set(COLOSSEUM_VERSION "unknown")
endif()

# === LIBRARY ===
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
list(REMOVE_ITEM SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/src/colosseum/main.cpp)
add_library(colosseum_core STATIC ${SOURCES})
target_include_directories(colosseum_core PUBLIC src)
target_compile_definitions(colosseum_core PRIVATE COLOSSEUM_VERSION="${COLOSSEUM_VERSION}")

# === EXECUTABLE ===
add_executable(colosseum src/colosseum/main.cpp)
target_link_libraries(colosseum PRIVATE colosseum_core)
