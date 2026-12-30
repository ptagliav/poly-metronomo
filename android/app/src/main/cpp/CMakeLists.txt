cmake_minimum_required(VERSION 3.22.1)
project("polym" C)

set(CMAKE_C_STANDARD 11)

add_library(polym SHARED
    jni_bridge.c
    ../../../../audio.c
)

target_include_directories(polym PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../../../../
)

find_library(log-lib log)

target_link_libraries(polym
    ${log-lib}
    m
)
