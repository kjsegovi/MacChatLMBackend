#include "controllers/http_helper.h"
#include <drogon/drogon.h>
#include <drogon/HttpClient.h>
#include <drogon/HttpRequest.h>
#include <exception>

using namespace drogon;

void apply_auth(const HttpRequestPtr& req, const ModelConfig& model) {
    if (model.auth != "none") {
        req->addHeader("api_key", model.auth);
    }
}

Task<json> check_model_health_coro(const ModelConfig& model) {
    json entry = {
        {"model_id", model.id},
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
