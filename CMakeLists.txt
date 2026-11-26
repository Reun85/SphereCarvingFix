cmake_minimum_required(VERSION 3.6)
cmake_policy(SET CMP0076 NEW)
set(CMAKE_POLICY_VERSION_MINIMUM 3.6)


project(SphereCarving)

# Keep all build artifacts (including the executable) inside the build folder
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(glfw)
include(glm)
include(glew)

add_subdirectory(src)