cmake_minimum_required(VERSION 3.20)
project(matching_engine C)

set(CMAKE_C_STANDARD 11)

execute_process(
        COMMAND /usr/libexec/java_home
        OUTPUT_VARIABLE MAC_JAVA_HOME
        OUTPUT_STRIP_TRAILING_WHITESPACE
)

message(STATUS "Dynamically found Java Home: ${MAC_JAVA_HOME}")

include_directories(${MAC_JAVA_HOME}/include)
include_directories(${MAC_JAVA_HOME}/include/darwin)

add_library(engine SHARED engine.c
        engine.c)