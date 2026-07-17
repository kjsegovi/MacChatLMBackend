#include "temp_db_controller.h"

#include <chrono>
#include <fstream>
#include <nlohmann/json.hpp>
#include <stdexcept>

using json = nlohmann::json;

#ifndef MACCHAT_TEMP_DB_PATH
#define MACCHAT_TEMP_DB_PATH "db/tmp_db.json"
#endif

namespace {

std::optional<std::chrono::sys_seconds> parse_last_checked(const json& value) {
    if (value.is_null()) {
        return std::nullopt;
    }

    const std::string date = value.get<std::string>();
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        throw std::runtime_error("last_checked must use YYYY-MM-DD format");
    }

    const std::chrono::year_month_day parsed_date{
        std::chrono::year{std::stoi(date.substr(0, 4))},
        std::chrono::month{static_cast<unsigned>(std::stoi(date.substr(5, 2)))},
        std::chrono::day{static_cast<unsigned>(std::stoi(date.substr(8, 2)))}
    };

    if (!parsed_date.ok()) {
        throw std::runtime_error("last_checked contains an invalid date");
    }

    return std::chrono::time_point_cast<std::chrono::seconds>(
        std::chrono::sys_days{parsed_date}
    );
}

ModelConfig model_config_from_json(const json& value) {
    const auto& capabilities = value.at("capabilities");
    const auto& reasoning = value.at("reasoning");
    const auto& limits = value.at("limits");
    const auto& routing = value.at("routing");

    ModelConfig config{};
    config.name = value.at("name").get<std::string>();
    config.provider = value.at("provider").get<std::string>();
    config.base_url = value.at("base_url").get<std::string>();
    config.model = value.at("model").get<std::string>();
    config.auth = value.at("auth").get<std::string>();
    config.enabled = value.at("enabled").get<bool>();
    config.api_style = value.at("api_style").get<std::string>();

    config.capabilities.tools = capabilities.at("tools").get<bool>();
    config.capabilities.reasoning = capabilities.at("reasoning").get<bool>();
    config.capabilities.vision = capabilities.at("vision").get<bool>();
    config.capabilities.streaming = capabilities.at("streaming").get<bool>();

    config.reasoning.supported = reasoning.at("supported").get<bool>();
    config.reasoning.levels = reasoning.at("levels").get<std::vector<std::string>>();
    config.reasoning.default_level = reasoning.at("default_level").get<std::string>();

    config.limits.max_tokens = limits.at("max_tokens").get<int>();
    config.routing.tags = routing.at("tags").get<std::vector<std::string>>();
    config.routing.priority = routing.at("priority").get<int>();
    config.health = value.at("health").get<std::string>();

    if (const auto last_checked = value.find("last_checked");
        last_checked != value.end()) {
        config.last_checked = parse_last_checked(*last_checked);
    }

    return config;
}

} // namespace

std::optional<ModelConfig> get_model(const std::string& model_name) {
    std::ifstream database{MACCHAT_TEMP_DB_PATH};
    if (!database.is_open()) {
        throw std::runtime_error(
            "Unable to open model database: " MACCHAT_TEMP_DB_PATH
        );
    }

    json data;
    database >> data;

    const auto& models = data.at("models");
    if (!models.is_array()) {
        throw std::runtime_error("The models field must be a JSON array");
    }

    for (const auto& model : models) {
        if (model.at("name").get<std::string>() == model_name ||
            model.at("model").get<std::string>() == model_name) {
            return model_config_from_json(model);
        }
    }

    return std::nullopt;
}
