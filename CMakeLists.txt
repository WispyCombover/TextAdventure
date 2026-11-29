cmake_minimum_required(VERSION 3.16)
project(MimirOS CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Alle .cpp-filer i mappen (nye filer plukkes opp automatisk ved neste cmake-kjøring)
file(GLOB SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/*.cpp")
add_executable(mimir ${SOURCES})
