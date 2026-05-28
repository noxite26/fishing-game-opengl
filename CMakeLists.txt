cmake_minimum_required(VERSION 3.10)
project(SunsetShoreFishingAdventure)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find OpenGL
find_package(OpenGL REQUIRED)

# Find GLUT (FreeGLUT on Linux/Windows, framework on macOS)
find_package(GLUT REQUIRED)

add_executable(fishing_adventure fishing_adventure.cpp)

# Suppress deprecation warnings on macOS (for older OpenGL API usage)
if(APPLE)
    target_compile_options(fishing_adventure PRIVATE "-Wno-deprecated-declarations")
endif()

target_include_directories(fishing_adventure PRIVATE ${OPENGL_INCLUDE_DIR} ${GLUT_INCLUDE_DIR})
target_link_libraries(fishing_adventure PRIVATE ${OPENGL_LIBRARIES} ${GLUT_LIBRARY})
