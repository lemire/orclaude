cmake_minimum_required(VERSION 3.25)
project(orion-reborn CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /permissive- /Zc:__cplusplus)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ----------------------------------------------------------------------------
# Dependencies via CPM
# ----------------------------------------------------------------------------
include(cmake/CPM.cmake)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
set(SUPPORT_CUSTOM_FRAME_CONTROL ON CACHE BOOL "" FORCE)

CPMAddPackage(
  NAME raylib
  GITHUB_REPOSITORY raysan5/raylib
  GIT_TAG 5.5
)

CPMAddPackage(
  NAME imgui
  GITHUB_REPOSITORY ocornut/imgui
  GIT_TAG v1.92.0
  DOWNLOAD_ONLY YES
)

CPMAddPackage(
  NAME rlImGui
  GITHUB_REPOSITORY raylib-extras/rlImGui
  GIT_TAG main
  DOWNLOAD_ONLY YES
)

set(SIMDJSON_DEVELOPER_MODE OFF CACHE BOOL "" FORCE)
CPMAddPackage(
  NAME simdjson
  GITHUB_REPOSITORY simdjson/simdjson
  GIT_TAG v3.10.1
  OPTIONS "SIMDJSON_BUILD_STATIC_LIB ON"
)

# ----------------------------------------------------------------------------
# Dear ImGui (compiled as a static library, since it ships .cpp only)
# ----------------------------------------------------------------------------
add_library(imgui STATIC
  ${imgui_SOURCE_DIR}/imgui.cpp
  ${imgui_SOURCE_DIR}/imgui_draw.cpp
  ${imgui_SOURCE_DIR}/imgui_tables.cpp
  ${imgui_SOURCE_DIR}/imgui_widgets.cpp
  ${imgui_SOURCE_DIR}/imgui_demo.cpp
)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR})

# ----------------------------------------------------------------------------
# rlImGui bridge
# ----------------------------------------------------------------------------
add_library(rlImGui STATIC ${rlImGui_SOURCE_DIR}/rlImGui.cpp)
target_include_directories(rlImGui PUBLIC ${rlImGui_SOURCE_DIR})
target_link_libraries(rlImGui PUBLIC imgui raylib)

# ----------------------------------------------------------------------------
# Orion Reborn executable
# ----------------------------------------------------------------------------
file(GLOB_RECURSE ORION_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/src/*.cpp
)

add_executable(orion-reborn ${ORION_SOURCES})

target_include_directories(orion-reborn PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(orion-reborn PRIVATE raylib imgui rlImGui simdjson)

if(APPLE)
  target_link_libraries(orion-reborn PRIVATE "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()

set_target_properties(orion-reborn PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
