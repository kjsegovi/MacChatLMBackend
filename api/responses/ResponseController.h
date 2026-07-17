#pragma once

#include "drogon/HttpController.h"
#include "drogon/HttpTypes.h"

using namespace drogon;



class Chat : public drogon::HttpController<Chat>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(Chat::responses, "/v1/responses", Post);
    METHOD_LIST_END

    void responses(const HttpRequestPtr& req, std::function<void(const HttpResponsePtr&)>&& callback);

  private:
    static drogon::HttpResponsePtr makeErrorResponse(
      drogon::HttpStatusCode status, 
      const std::string& message,
      const std::string& type = "invalid_request_error",
      const std::string& code = ""
    );
};
