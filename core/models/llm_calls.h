#ifndef MACCHATLM_LLM_CALLS_H
#define MACCHATLM_LLM_CALLS_H

#include <drogon/HttpRequest.h>
#include <drogon/utils/coroutine.h>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include "models.h"

struct UpstreamLlmResponse {
    int status_code;
    std::string body;
};

void apply_auth(const drogon::HttpRequestPtr& req, const ModelConfig& model);
std::vector<ModelConfig> get_models();
drogon::Task<UpstreamLlmResponse> llm_proxy_coro(const ModelConfig& model,
                                                 const nlohmann::json& payload);
drogon::Task<ModelResponse> llm_call_coro(const ModelConfig& model, const std::string& prompt);

#endif // MACCHATLM_LLM_CALLS_H
