#pragma once

#include "core/models/models.h"

#include <optional>
#include <string>

std::optional<ModelConfig> get_model(const std::string& model_name);
