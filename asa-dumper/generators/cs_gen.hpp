#pragma once
#include <string>
#include "../external/json.hpp"

using json = nlohmann::json;

std::size_t GenerateCSFiles(const json& j, const std::string& outputDir);