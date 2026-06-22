cmake_minimum_required(VERSION 4.2)
project(MacChatLM)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(.)
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(CURL REQUIRED)

add_executable(MacChatLM
        main.cpp
        models/llm_calls.cpp
        models/llm_calls.h
        models/models.h)

target_link_libraries(MacChatLM PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
