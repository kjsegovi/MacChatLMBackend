#pragma once

#include "drogon/HttpController.h"
#include "drogon/HttpTypes.h"
#include <drogon/HttpSimpleController.h>

using namespace drogon;

class Health : public drogon::HttpController<Health>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(Health::basicHealth, "/health", Get);
    ADD_METHOD_TO(Health::modelHealth, "/health/models", Get);
    METHOD_LIST_END

    void basicHealth(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void modelHealth(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
};
