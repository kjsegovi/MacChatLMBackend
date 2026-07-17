#include "Health.h"
#include "drogon/HttpRequest.h"
#include "drogon/HttpResponse.h"
#include "drogon/HttpTypes.h"
#include "core/models/llm_calls.h"
#include <drogon/drogon.h>
#include <drogon/utils/coroutine.h>
#include <nlohmann/json.hpp>
#include <utility>
#include <vector>

using json = nlohmann::json;
using namespace drogon;

Task<json> check_model_health_coro(const ModelConfig& model) {
    json entry = {
        {"model", model.name},
    };

    if (!model.enabled) {
        entry["status"] = "disabled";
        co_return entry;
    }

    auto client = HttpClient::newHttpClient(model.base_url, app().getLoop());
    auto req = HttpRequest::newHttpRequest();
    req->setMethod(Get);
    req->setPath("/health");
    apply_auth(req, model);

    try {
        auto resp = co_await client->sendRequestCoro(req, 10.0);
        if (resp->getStatusCode() < 400) {
            entry["status"] = "ok";
        } else {
            entry["status"] = "error";
        }
    } catch (const std::exception&) {
        entry["status"] = "error";
    }

    co_return entry;
}

void Health::basicHealth(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback)
{
    json body = {{"status", "ok"}};
    auto response = HttpResponse::newHttpResponse();
    response->setBody(body.dump());
    response->setContentTypeCode(CT_APPLICATION_JSON);
    callback(response);
}

void Health::modelHealth(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) {
    async_run([callback = std::move(callback)]() mutable -> Task<> {
        auto models = get_models();

        if (models.empty()) {
            json body = {{"status", "error"}, {"message", "There was an issue loading the models"}};
            auto response = HttpResponse::newHttpResponse();
            response->setBody(body.dump());
            response->setContentTypeCode(CT_APPLICATION_JSON);
            response->setStatusCode(k500InternalServerError);
            callback(response);
            co_return;
        }

        std::vector<Task<json>> tasks;
        tasks.reserve(models.size());
        for (const auto& model : models) {
            tasks.push_back(check_model_health_coro(model));
        }

        auto entries = co_await when_all(std::move(tasks));

        json models_health = json::array();
        for (auto& entry : entries) {
            models_health.push_back(std::move(entry));
        }

        json response_json = {{"status", "ok"}, {"models", models_health}};
        auto response = HttpResponse::newHttpResponse();
        response->setBody(response_json.dump());
        response->setStatusCode(k200OK);
        response->setContentTypeCode(CT_APPLICATION_JSON);
        callback(response);
    });
}
