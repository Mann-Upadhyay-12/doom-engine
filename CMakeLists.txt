cmake_minimum_required(VERSION 3.16)
project(DoomBSP C)

# ---- Compiler flags ----
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g -fsanitize=address -fno-omit-frame-pointer")

# ---- Source files ----
set(SRC_FILES
    App.c
    engine/bsp.c
    engine/load_map.c
    gameplay/player.c
    render/renderer.c
    engine/basic.c
    engine/traverse_bsp.c
    render/rendererUI.c
    gameplay/collision.c
  )

# ---- Include directories ----
include_directories(
    engine
    gameplay
    render
)

# ---- Executable ----
add_executable(doom ${SRC_FILES})

# ---- SDL2 ----
find_package(SDL2 REQUIRED)
include_directories(${SDL2_INCLUDE_DIRS})
target_link_libraries(doom ${SDL2_LIBRARIES} m)  # m = math library

# ---- Custom target to run with stderr redirected ----
add_custom_target(run
    COMMAND ${CMAKE_CURRENT_BINARY_DIR}/doom 2> ${CMAKE_SOURCE_DIR}/test/debug
    DEPENDS doom
    WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    COMMENT "Running doom and redirecting errors to test/debug"
)
