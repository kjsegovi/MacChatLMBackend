#pragma once

#include "drogon/HttpResponse.h"
#include "models/models.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

std::optional<ModelConfig> resolve_openai_model(const std::vector<ModelConfig>& models,
                                                const std::string& requested_model);

std::string extract_chat_input(const nlohmann::json& messages);

nlohmann::json build_chat_completion_response(const ModelConfig& model,
                                              const ModelResponse& result);

drogon::HttpResponsePtr openai_error_response(int status_code,
                                              const std::string& message,
                                              const std::string& type = "invalid_request_error",
                                              const std::string& code = "");
