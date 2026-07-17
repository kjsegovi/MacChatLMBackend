cmake_minimum_required(VERSION 4.2)
project(MacChatLM)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

find_package(Drogon CONFIG REQUIRED)

add_executable(MacChatLM
        app/main.cc
        api/health/Health.cc
        api/health/Health.h
        api/models/Models.cc
        api/models/Models.h
        api/responses/ResponseController.cc
        api/responses/ResponseController.h
        core/models/llm_calls.cc
        core/models/llm_calls.h
        core/models/models.h
        db/temp_db_controller.cc
)

target_include_directories(MacChatLM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/api
    ${CMAKE_CURRENT_SOURCE_DIR}/core
)

target_link_libraries(MacChatLM PRIVATE
    nlohmann_json::nlohmann_json
    Drogon::Drogon
)
