cmake_minimum_required(VERSION 4.2)
project(MacChatLM)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include_directories(.)
include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(Drogon CONFIG REQUIRED)

add_executable(MacChatLM
        main.cc
        models/llm_calls.cc
        models/llm_calls.h
        models/models.h
        controllers/Health.h
        controllers/Health.cc
        controllers/Chat.h
        controllers/Chat.cc
        controllers/openai_compat.cc
        controllers/openai_compat.h
        controllers/http_helper.cc
        controllers/http_helper.h
)

target_link_libraries(MacChatLM PRIVATE
    nlohmann_json::nlohmann_json
    Drogon::Drogon
)
