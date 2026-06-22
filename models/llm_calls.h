#ifndef MACCHATLM_LLM_CALLS_H
#define MACCHATLM_LLM_CALLS_H

#include <vector>
#include "models.h"

std::vector<ModelConfig> get_models();
int llm_health_check(const ModelConfig &model);
ModelResponse llm_call(const ModelConfig& model, const std::string& prompt);

#endif //MACCHATLM_LLM_CALLS_H