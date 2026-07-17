#pragma once

#include "drogon/HttpController.h"
#include "drogon/HttpTypes.h"
#include <drogon/HttpSimpleController.h>

using namespace drogon;

class Models : public drogon::HttpController<Models> 
{
    public:
        METHOD_LIST_BEGIN
        ADD_METHOD_TO(Models::getModels, "/model", Get);
        METHOD_LIST_END

    void getModels(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
};