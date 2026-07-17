#ifndef MACCHATLM_MODELS_H
#define MACCHATLM_MODELS_H
#include <chrono>
#include <optional>
#include <string>
#include <vector>

struct ModelReasoning {
    bool supported;
    std::vector<std::string> levels;
    std::string default_level;
};

struct ModelCapabilities {
    bool tools;
    bool reasoning;
    bool vision;
    bool streaming;
};

struct ModelLimits {
    int max_tokens;
};

struct ModelRouting {
    std::vector<std::string> tags;
    int priority;
};

struct ModelConfig {
    std::string name;
    std::string provider;
    std::string base_url;
    std::string model;
    std::string auth;
    bool enabled;
    std::string api_style;
    ModelCapabilities capabilities;
    ModelReasoning reasoning;
    ModelLimits limits;
    ModelRouting routing;
    std::string health;
    std::optional<std::chrono::sys_seconds> last_checked;

};

struct ModelResponse {
    int status_code;
    std::string thinking;
    std::string response;
};

#endif //MACCHATLM_MODELS_H
