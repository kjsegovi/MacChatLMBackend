#include "llm_calls.h"
#include "models.h"
#include <cstddef>
#include <cstdio>
#include <curl/curl.h>
#include <curl/easy.h>
#include <string>
#include <iostream>
#include <fstream>
#include <nlohmann/json.hpp>
#include <vector>
using json = nlohmann::json;

using namespace std;

std::vector<ModelConfig> get_models() {
    string models_file = "users/models/models.json";
    ifstream models_file_stream(models_file);
    if (!models_file_stream.is_open()) {
        // Need to handle this error better 
        return vector<ModelConfig> {};
    }

    nlohmann::json models_json;
    json data = json::parse(models_file_stream);
    vector<ModelConfig> models;
    for (const auto& model : data["models"]) {
        ModelConfig model_config {};
        model_config.id = model["id"].get<string>();
        model_config.name = model["name"].get<string>();
        model_config.provider = model["provider"].get<string>();
        model_config.base_url = model["base_url"].get<string>();
        model_config.model = model["model"].get<string>();
        model_config.auth = model["auth"].get<string>();
        model_config.enabled = model["enabled"].get<bool>();
        model_config.api_style = model["api-style"].get<string>();

        // set up reasoning
        ModelReasoning reasoning {};
        reasoning.supported = model["capabilities"]["reasoning"]["supported"].get<bool>();
        reasoning.levels = model["capabilities"]["reasoning"]["levels"].get<vector<string>>();
        reasoning.default_level = model["capabilities"]["reasoning"]["default"].get<string>();

        // set up capabilities 
        ModelCapabilities capabilities {};
        capabilities.tools = model["capabilities"]["tools"].get<bool>();
        capabilities.vision = model["capabilities"]["vision"].get<bool>();
        capabilities.streaming = model["capabilities"]["streaming"].get<bool>();
        capabilities.reasoning = reasoning;
        model_config.capabilities = capabilities;

        

        // set up limits
        ModelLimits limits {};
        limits.max_tokens = model["limits"]["max_tokens"].get<int>();
        model_config.limits = limits;

        // set up routing 
        ModelRouting routing {};
        routing.tags = model["routing"]["tags"].get<std::vector<string>>();
        routing.priority = model["routing"]["priority"].get<int>();
        model_config.routing = routing;

        models.push_back(model_config);
    }

    return models;
}

int llm_health_check(const ModelConfig& model) {
    const char* ai_endpoint = model.base_url.c_str();
    const char* ai_api = model.auth.c_str();
    string ai_health_call;
    if (strcmp(ai_api, "none") == 0) 
        ai_health_call = static_cast<string>(ai_endpoint) + "/health";
    else
        ai_health_call = static_cast<string>(ai_endpoint) + "/health?api_key=" + ai_api;

    cout << "AI Health Call: " << ai_health_call << endl;
        
    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if (result != CURLE_OK)
        return (int)result;

    CURL *curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, ai_health_call.c_str());
        curl_easy_setopt(curl, CURLOPT_CA_CACHE_TIMEOUT, 604800L);
        curl_slist *headers = nullptr;
        if (strcmp(ai_api, "optional") != 0) {
            const string tokens = string("api_key: ") + ai_api;
            headers = curl_slist_append(headers, tokens.c_str());
        }
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

        result = curl_easy_perform(curl);
        if (result != CURLE_OK)
            fprintf(stderr, "curl_easy_perform() failed %s\n", curl_easy_strerror(result));

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();

    return (int)result;
}

static size_t write_callback(void* contents, size_t size, size_t nmemb, void* userp) {
    size_t total = size * nmemb;
    static_cast<std::string*>(userp)->append(static_cast<char *>(contents), total);
    return total;
}

ModelResponse llm_call(const ModelConfig& model, const string& prompt) {
    const char* ai_endpoint = model.base_url.c_str();
    const char* ai_api = model.auth.c_str();
    string ai_call = static_cast<string>(ai_endpoint) + "/responses";

    cout << "AI llm_call endpoint: " << ai_call << endl;

    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if (result != CURLE_OK)
        return {500, "", "There was an error with setting up CURL"};

    // set up the headers and body to send 
    ModelResponse response{};
    json payload = {
        {"model", model.model},
        {"input", prompt}
    };
    string post_body = payload.dump();
    string body;
    CURL *curl = curl_easy_init();
    if (curl) {

        curl_easy_setopt(curl, CURLOPT_URL, ai_call.c_str());
        curl_easy_setopt(curl, CURLOPT_CA_CACHE_TIMEOUT, 604800L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 120L);
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);

        long http_code = 0;

        curl_slist *headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        if (strcmp(ai_api, "none") != 0) {
            const string tokens = string("api_key: ") + ai_api;
            headers = curl_slist_append(headers, tokens.c_str());
        }
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, post_body.c_str());

        result = curl_easy_perform(curl);
        if (result != CURLE_OK)
            fprintf(stderr, "curl_easy_perform() failed %s\n", curl_easy_strerror(result));

        curl_easy_getinfo(curl, CURLINFO_HTTP_CODE, &http_code);
        
        json body_response = json::parse(body);
        
        response.status_code = http_code;
        response.thinking = body_response["output"][0]["content"][0]["text"].get<string>();
        response.response = body_response["output"][1]["content"][0]["text"].get<string>();

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
    }

    curl_global_cleanup();
    
    return response;
}