#pragma once
#include <string>
#include "../external/json.hpp"

using json = nlohmann::json;

std::size_t GenerateHPPFiles(const json& j, const std::string& outputDir);