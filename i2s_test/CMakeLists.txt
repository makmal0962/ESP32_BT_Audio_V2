cmake_minimum_required(VERSION 3.16)

set(IDF_PATH "$ENV{IDF_PATH}" CACHE PATH "Path to ESP-IDF")
if(NOT IDF_PATH)
    set(IDF_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../esp-idf")
endif()

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(i2s_test)