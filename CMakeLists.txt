cmake_minimum_required(VERSION 3.16)
project(SkiJumpingSeasonSim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Every .cpp in src/ is compiled automatically, so nobody has to edit this file.
file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/*.cpp)

add_executable(ski_sim ${SOURCE_FILES})
target_include_directories(ski_sim PRIVATE ${CMAKE_SOURCE_DIR}/src)
target_compile_options(ski_sim PRIVATE -Wall -Wextra)
