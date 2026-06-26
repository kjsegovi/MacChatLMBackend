#include "Chat.h"
#include "controllers/openai_compat.h"
#include "drogon/HttpRequest.h"
#include "drogon/HttpResponse.h"
#include "drogon/HttpTypes.h"
#include "models/llm_calls.h"
#include <drogon/utils/coroutine.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace drogon;

static json parse_request_body(const HttpRequestPtr& req,
                               std::function<void(const HttpResponsePtr&)>& callback,
                               bool& ok) {
    try {
        ok = true;
        return json::parse(req->getBody());
    } catch (const json::exception&) {
        callback(openai_error_response(k400BadRequest, "Invalid JSON body"));
        ok = false;
        return {};
    }
}

void Chat::chatCompletions(const HttpRequestPtr& req,
                           std::function<void(const HttpResponsePtr&)>&& callback) {
    async_run([req, callback = std::move(callback)]() mutable -> Task<> {
        bool parsed_ok = false;
        const json request_body = parse_request_body(req, callback, parsed_ok);
        if (!parsed_ok) {
            co_return;
        }

        if (!request_body.contains("messages") || !request_body["messages"].is_array() ||
            request_body["messages"].empty()) {
            callback(openai_error_response(k400BadRequest,
                                             "Missing required field: messages",
                                             "invalid_request_error",
                                             "missing_messages"));
            co_return;
        }

        const std::string requested_model =
            request_body.contains("model") && request_body["model"].is_string()
                ? request_body["model"].get<std::string>()
                : "";

        auto models = get_models();
        if (models.empty()) {
            callback(openai_error_response(k500InternalServerError,
                                           "There was an issue loading the models",
                                           "server_error"));
            co_return;
        }

        const auto model = resolve_openai_model(models, requested_model);
        if (!model.has_value()) {
            callback(openai_error_response(k404NotFound,
                                           "The model `" + requested_model + "` does not exist",
                                           "invalid_request_error",
                                           "model_not_found"));
            co_return;
        }

        if (!model->enabled) {
            callback(openai_error_response(k400BadRequest,
                                           "Requested model is disabled",
                                           "invalid_request_error",
                                           "model_disabled"));
            co_return;
        }

        const std::string prompt = extract_chat_input(request_body["messages"]);
        if (prompt.empty()) {
            callback(openai_error_response(k400BadRequest,
                                           "Could not extract user content from messages",
                                           "invalid_request_error",
                                           "invalid_messages"));
            co_return;
        }

        const ModelResponse result = co_await llm_call_coro(*model, prompt);
        if (result.status_code >= 400) {
            callback(openai_error_response(k502BadGateway,
                                             result.response.empty() ? "Upstream model request failed"
                                                                   : result.response,
                                             "server_error",
                                             "upstream_error"));
            co_return;
        }

        auto response = HttpResponse::newHttpResponse();
        response->setBody(build_chat_completion_response(*model, result).dump());
        response->setContentTypeCode(CT_APPLICATION_JSON);
        response->setStatusCode(k200OK);
        callback(response);
    });
}

void Chat::responses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    async_run([req, callback = std::move(callback)]() mutable -> Task<> {
        bool parsed_ok = false;
        json request_body = parse_request_body(req, callback, parsed_ok);
        if (!parsed_ok) {
            co_return;
        }

        const std::string requested_model =
            request_body.contains("model") && request_body["model"].is_string()
                ? request_body["model"].get<std::string>()
                : "";

        auto models = get_models();
        if (models.empty()) {
            callback(openai_error_response(k500InternalServerError,
                                           "There was an issue loading the models",
                                           "server_error"));
            co_return;
        }

        const auto model = resolve_openai_model(models, requested_model);
        if (!model.has_value()) {
            callback(openai_error_response(k404NotFound,
                                           "The model `" + requested_model + "` does not exist",
                                           "invalid_request_error",
                                           "model_not_found"));
            co_return;
        }

        if (!model->enabled) {
            callback(openai_error_response(k400BadRequest,
                                           "Requested model is disabled",
                                           "invalid_request_error",
                                           "model_disabled"));
            co_return;
        }

        request_body["model"] = model->model;

        const UpstreamLlmResponse upstream = co_await llm_proxy_coro(*model, request_body);

        auto response = HttpResponse::newHttpResponse();
        response->setBody(upstream.body);
        response->setContentTypeCode(CT_APPLICATION_JSON);
        response->setStatusCode(static_cast<HttpStatusCode>(upstream.status_code));
        callback(response);
    });
}
