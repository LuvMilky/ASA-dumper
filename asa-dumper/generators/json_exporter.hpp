#pragma once
#include <string>
#include "../core/structs.hpp"
#include "../external/json.hpp"

using json = nlohmann::json;

void SaveToJson(const DumpResult& data, const std::string& path);
json LoadJson(const std::string& path);
std::size_t GenerateJsonFiles(const json& j, const std::string& outputDir);