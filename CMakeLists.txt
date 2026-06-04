cmake_minimum_required(VERSION 3.20)
project(root C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -O3 -march=native -Wall -Wextra")

# Whisper
set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/whisper.cpp)

# cJSON
set(ENABLE_CJSON_TEST OFF CACHE BOOL "" FORCE)
add_subdirectory(vendor/cJSON)

# Source files
set(SOURCES
    main.c
    audio/capture.c
    stt/transcribe.c
    llm/agent.c
    tools/executor.c
    tools/platform_linux.c
    tts/speak.c
)

add_executable(root ${SOURCES})

target_include_directories(root PRIVATE
    ${CMAKE_SOURCE_DIR}
    ${CMAKE_SOURCE_DIR}/vendor/whisper.cpp
    ${CMAKE_SOURCE_DIR}/vendor/cJSON
)

target_link_libraries(root
    whisper
    cjson
    curl
    pthread
    m
)
