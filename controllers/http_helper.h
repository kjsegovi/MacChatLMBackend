#pragma once
#ifndef HTTP_HELPER_H
#define HTTP_HELPER_H

#include "models/models.h"
#include <drogon/HttpClient.h>
#include <drogon/utils/coroutine.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

void apply_auth(const drogon::HttpRequestPtr& req, const ModelConfig& model);
drogon::Task<json> check_model_health_coro(const ModelConfig& model);

#endif // HTTP_HELPER_H
