cmake_minimum_required(VERSION 2.4)

project(clover_engine_win95)

# OPTIMALIZATION
set(CMAKE_C_FLAGS_RELEASE   "${CMAKE_C_FLAGS_RELEASE} /O2")
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /O2")

add_definitions(
#    -DNO_SDL
)

# ---- Include + Lib dirs ----
include_directories(
    ${CMAKE_SOURCE_DIR}/../../src
)


# ---- Sources ----
set(CLOVERENGINE_GAME_SOURCES
    ../../src/main.cpp
)

# ---- Executable ----
add_executable(clover_engine ${CLOVERENGINE_GAME_SOURCES})

# ---- Link libraries (old style) ----
target_link_libraries(clover_engine
    winmm
)