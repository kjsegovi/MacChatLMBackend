#include "Models.h"
#include "drogon/HttpRequest.h"
#include "drogon/HttpResponse.h"
#include "drogon/HttpTypes.h"
#include "core/models/llm_calls.h"
#include <drogon/utils/coroutine.h>
#include <functional>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
using namespace drogon;

void Models::getModels(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback) 
{
        auto models = get_models(); 
        if (models.empty()) 
        {
            json response_json  = {{"status", "error"}, {"message", "Error loading the model data. Please check the json."}};
            auto response = HttpResponse::newHttpResponse();
            response->setBody(response_json.dump());
            response->setContentTypeCode(drogon::CT_APPLICATION_JSON);
            response->setStatusCode(drogon::k500InternalServerError);
            callback(response);
            return;
        }

        json models_json = json::array(); 
        for (const auto& model: models) {
            models_json.push_back({
                {"name", model.name},
                {"provider", model.provider},
                {"enabeld", model.enabled},
            });
        }

        json response_json = {{"status", "ok"}, {"models", models_json}};
        auto response = HttpResponse::newHttpResponse();
        response->setBody(response_json.dump());
        response->setStatusCode(drogon::k200OK);
        response->setContentTypeCode(CT_APPLICATION_JSON);
        callback(response);
}
