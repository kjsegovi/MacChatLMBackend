#pragma once

#include "drogon/HttpController.h"
#include "drogon/HttpTypes.h"

using namespace drogon;

class Chat : public drogon::HttpController<Chat>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(Chat::chatCompletions, "/v1/chat/completions", Post);
    ADD_METHOD_TO(Chat::responses, "/v1/responses", Post);
    METHOD_LIST_END

    void chatCompletions(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
    void responses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);
};
