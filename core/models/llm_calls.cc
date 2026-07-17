#include "llm_calls.h"
#include "models.h"
#include <drogon/drogon.h>
#include <drogon/HttpClient.h>
#include <drogon/HttpRequest.h>
#include <drogon/utils/coroutine.h>
#include <exception>
#include <fstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace drogon;
using namespace std;

void apply_auth(const HttpRequestPtr& req, const ModelConfig& model) {
    if (model.auth != "none") {
        req->addHeader("api_key", model.auth);
    }
}

std::vector<ModelConfig> get_models() {
    string models_file = "users/models/models.json";
    ifstream models_file_stream(models_file);
    if (!models_file_stream.is_open()) {
        return vector<ModelConfig> {};
    }

    json data = json::parse(models_file_stream);
    vector<ModelConfig> models;
    for (const auto& model : data["models"]) {
        ModelConfig model_config {};
        model_config.id = model["id"].get<string>();
        model_config.name = model["name"].get<string>();
        model_config.provider = model["provider"].get<string>();
        model_config.base_url = model["base_url"].get<string>();
        model_config.model = model["model"].get<string>();
        model_config.auth = model["auth"].get<string>();
        model_config.enabled = model["enabled"].get<bool>();
        model_config.api_style = model["api-style"].get<string>();

        ModelReasoning reasoning {};
        reasoning.supported = model["capabilities"]["reasoning"]["supported"].get<bool>();
        reasoning.levels = model["capabilities"]["reasoning"]["levels"].get<vector<string>>();
        reasoning.default_level = model["capabilities"]["reasoning"]["default"].get<string>();

        ModelCapabilities capabilities {};
        capabilities.tools = model["capabilities"]["tools"].get<bool>();
        capabilities.vision = model["capabilities"]["vision"].get<bool>();
        capabilities.streaming = model["capabilities"]["streaming"].get<bool>();
        capabilities.reasoning = reasoning;
        model_config.capabilities = capabilities;

        ModelLimits limits {};
        limits.max_tokens = model["limits"]["max_tokens"].get<int>();
        model_config.limits = limits;

        ModelRouting routing {};
        routing.tags = model["routing"]["tags"].get<vector<string>>();
        routing.priority = model["routing"]["priority"].get<int>();
        model_config.routing = routing;

        models.push_back(model_config);
    }

    return models;
}

static string inference_path_for(const ModelConfig& model) {
    if (model.api_style == "openai-response") {
        return "/responses";
    } // i need to make more conditions when I add more endpoints (maybe start with chat)
    return "/responses";
}

static void parse_model_response_body(const json& body, ModelResponse& out) {
    if (!body.contains("output") || !body["output"].is_array() || body["output"].empty()) {
        if (body.contains("error") && body["error"].is_object() &&
            body["error"].contains("message")) {
            out.response = body["error"]["message"].get<string>();
        }
        return;
    }

    for (const auto& item : body["output"]) {
        if (!item.contains("content") || !item["content"].is_array() || item["content"].empty()) {
            continue;
        }

        const auto& first_content = item["content"][0];
        if (!first_content.contains("text") || !first_content["text"].is_string()) {
            continue;
        }

        const string text = first_content["text"].get<string>();
        if (item.contains("type") && item["type"] == "reasoning") {
            out.thinking = text;
        } else if (out.response.empty()) {
            out.response = text;
        }
    }

    if (out.response.empty() && body["output"].size() > 1) {
        const auto& item = body["output"][1];
        if (item.contains("content") && item["content"].is_array() && !item["content"].empty() &&
            item["content"][0].contains("text")) {
            out.response = item["content"][0]["text"].get<string>();
        }
    }

    if (out.thinking.empty() && body["output"].size() > 0) {
        const auto& item = body["output"][0];
        if (item.contains("content") && item["content"].is_array() && !item["content"].empty() &&
            item["content"][0].contains("text")) {
            out.thinking = item["content"][0]["text"].get<string>();
        }
    }
}

Task<UpstreamLlmResponse> llm_proxy_coro(const ModelConfig& model, const json& payload) {
    UpstreamLlmResponse out{};

    auto client = HttpClient::newHttpClient(model.base_url, app().getLoop());
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Post);
    req->setPath(inference_path_for(model));
    req->setContentTypeCode(CT_APPLICATION_JSON);
    apply_auth(req, model);
    req->setBody(payload.dump());

    try {
        auto resp = co_await client->sendRequestCoro(req, 120.0);
        out.status_code = static_cast<int>(resp->getStatusCode());
        out.body = resp->getBody();
    } catch (const exception& e) {
        out.status_code = 500;
        out.body = json{{"error", {{"message", e.what()}, {"type", "server_error"}}}}.dump();
    }

    co_return out;
}

Task<ModelResponse> llm_call_coro(const ModelConfig& model, const string& prompt) {
    ModelResponse out{};
    json payload = {
        {"model", model.model},
        {"input", prompt},
    };

    const UpstreamLlmResponse upstream = co_await llm_proxy_coro(model, payload);
    out.status_code = upstream.status_code;

    if (upstream.status_code >= 400) {
        try {
            const json body = json::parse(upstream.body);
            parse_model_response_body(body, out);
        } catch (const json::exception&) {
            out.response = upstream.body;
        }
        co_return out;
    }

    try {
        const json body = json::parse(upstream.body);
        parse_model_response_body(body, out);
    } catch (const json::exception& e) {
        out.status_code = 500;
        out.response = e.what();
    }

    co_return out;
}
