#include "ResponseController.h"
#include "drogon/HttpClient.h"
#include "drogon/HttpRequest.h"
#include "drogon/HttpResponse.h"
#include "drogon/HttpTypes.h"
#include "core/models/llm_calls.h"
#include "drogon/HttpClient.h"
#include <drogon/utils/coroutine.h>
#include <nlohmann/json.hpp>
#include "db/temp_db_controller.h"

using json = nlohmann::json;
using namespace drogon;

HttpResponsePtr Chat::makeErrorResponse(
    HttpStatusCode status,
    const std::string& message, 
    const std::string& type, 
    const std::string& code) 
{
    json body = {
        {"error", {
            {"message", message},
            {"type", type},
            {"param", nullptr},
            {"code", code.empty() ? json(nullptr) : json(code)}
        }}
    };

    auto response = HttpResponse::newHttpResponse();
    response->setStatusCode(status);
    response->setContentTypeCode(CT_APPLICATION_JSON);
    response->setBody(body.dump());

    return response; 
}

static std::optional<json> parse_request_body(const HttpRequestPtr& req) {
    try {
        return json::parse(req->getBody());
    } catch (const json::parse_error&) {
        return std::nullopt;
    }
}

void Chat::responses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    async_run([req, callback = std::move(callback)]() mutable -> Task<> {
        auto parsed_body = parse_request_body(req);
        if (!parsed_body) {
            callback(Chat::makeErrorResponse(
                k400BadRequest,
                "Invalid JSON Body"
            ));
            co_return;
        }

        json request_body = std::move(*parsed_body);
        if (!request_body.contains("model") || !request_body["models"].is_string()) { 
            callback(Chat::makeErrorResponse(
                k400BadRequest,
                "The `model` muse be a string."
            ));
            co_return;
        }

        std::string requested_model_name = request_body["model"].get<std::string>();
        auto models = get_models();
        
        // model exists? 
        std::optional<ModelConfig> model_set = get_model(requested_model_name); 
        if (!model_set) {
            callback(Chat::makeErrorResponse(
                k500InternalServerError,
                "Error getting data from model"
            ));
            co_return;
        }

        ModelConfig model = std::move(*model_set); 

        auto client = HttpClient::newHttpClient(model.base_url, app().getLoop());
        auto req = HttpRequest::newHttpRequest();
        req->setMethod(Post);
        req->setPath("/v1/responses");
        req->setContentTypeCode(CT_APPLICATION_JSON);
        req->addHeader(
            "Authorization",
            "Bearer" + api_key
        );

        try {
            auto upstream_response =
                co_await client->sendRequestCoro(req, 120.0);

            auto response = HttpResponse::newHttpResponse();
            response->setStatusCode(upstream_response->getStatusCode());
            response->setContentTypeCode(CT_APPLICATION_JSON);
            response->setBody(std::string(upstream_response->getBody()));

            callback(response);
        } catch (const HttpException& error) {
            callback(Chat::makeErrorResponse(
                k502BadGateway,
                error.what(),
                "server_error"
            ));
        }

        co_return;
    });
}
