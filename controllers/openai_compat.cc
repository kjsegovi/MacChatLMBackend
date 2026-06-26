#include "controllers/openai_compat.h"
#include <chrono>
#include <drogon/HttpResponse.h>

using json = nlohmann::json;
using namespace drogon;

static std::string make_openai_id(const std::string& prefix) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return prefix + std::to_string(ms);
}

static std::string message_content_as_string(const json& message) {
    if (!message.contains("content")) {
        return "";
    }

    const auto& content = message["content"];
    if (content.is_string()) {
        return content.get<std::string>();
    }

    if (content.is_array()) {
        std::string combined;
        for (const auto& part : content) {
            if (part.contains("text") && part["text"].is_string()) {
                if (!combined.empty()) {
                    combined += "\n";
                }
                combined += part["text"].get<std::string>();
            } else if (part.contains("type") && part["type"] == "input_text" &&
                       part.contains("text") && part["text"].is_string()) {
                if (!combined.empty()) {
                    combined += "\n";
                }
                combined += part["text"].get<std::string>();
            }
        }
        return combined;
    }

    return "";
}

std::optional<ModelConfig> resolve_openai_model(const std::vector<ModelConfig>& models,
                                                const std::string& requested_model) {
    if (requested_model.empty()) {
        for (const auto& model : models) {
            if (model.enabled) {
                return model;
            }
        }
        return std::nullopt;
    }

    for (const auto& model : models) {
        if (model.id == requested_model || model.name == requested_model ||
            model.model == requested_model) {
            return model;
        }
    }

    return std::nullopt;
}

std::string extract_chat_input(const json& messages) {
    std::string combined;
    for (const auto& message : messages) {
        if (!message.is_object() || !message.contains("role")) {
            continue;
        }

        const std::string role = message["role"].get<std::string>();
        const std::string content = message_content_as_string(message);
        if (content.empty()) {
            continue;
        }

        if (!combined.empty()) {
            combined += "\n\n";
        }
        combined += role + ": " + content;
    }

    return combined;
}

json build_chat_completion_response(const ModelConfig& model, const ModelResponse& result) {
    const auto created = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();

    json message = {
        {"role", "assistant"},
        {"content", result.response},
    };

    if (!result.thinking.empty()) {
        message["reasoning_content"] = result.thinking;
    }

    return {
        {"id", make_openai_id("chatcmpl-")},
        {"object", "chat.completion"},
        {"created", created},
        {"model", model.model},
        {"choices",
         json::array({{
             {"index", 0},
             {"message", message},
             {"finish_reason", "stop"},
         }})},
        {"usage",
         {
             {"prompt_tokens", 0},
             {"completion_tokens", 0},
             {"total_tokens", 0},
         }},
    };
}

HttpResponsePtr openai_error_response(int status_code,
                                      const std::string& message,
                                      const std::string& type,
                                      const std::string& code) {
    json body = {
        {"error",
         {
             {"message", message},
             {"type", type},
             {"param", nullptr},
             {"code", code.empty() ? nullptr : json(code)},
         }},
    };

    auto response = HttpResponse::newHttpResponse();
    response->setBody(body.dump());
    response->setContentTypeCode(CT_APPLICATION_JSON);
    response->setStatusCode(static_cast<HttpStatusCode>(status_code));
    return response;
}
