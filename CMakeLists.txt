cmake_minimum_required(VERSION 3.16)
project(MimirOS CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(mimir ${SOURCES})
target_include_directories(mimir PRIVATE "${CMAKE_SOURCE_DIR}/include")
