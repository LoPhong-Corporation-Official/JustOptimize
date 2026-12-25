cmake_minimum_required(VERSION 3.16)
project(JustOptimize VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(cleanup-tool
    src/main.cpp
    src/scanner.cpp
    src/ui.cpp
)

target_include_directories(cleanup-tool PRIVATE src)

target_compile_options(cleanup-tool PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -O2
)

target_link_libraries(cleanup-tool PRIVATE
    Threads::Threads
    ${CMAKE_DL_LIBS}
)

add_custom_command(TARGET cleanup-tool POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:cleanup-tool>/assets
    COMMENT "Copying SVG icon assets..."
)
