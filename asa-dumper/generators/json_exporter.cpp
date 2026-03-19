#include "json_exporter.hpp"
#include <fstream>
#include <filesystem>

namespace fs = std::filesystem;

static bool WriteJsonFile(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;
    out << j.dump(4);
    return true;
}

void SaveToJson(const DumpResult& data, const std::string& path) {
    json j;
    j["game"] = "ARK Survival Ascended";

    for (const auto& [name, addr] : data.globals) {
        j["offsets"][name] = addr;
    }

    for (const auto& [cls, info] : data.classes) {
        for (const auto& [fieldName, field] : info.fields) {
            j["classes"][cls]["fields"][fieldName]["offset"] = field.offset;
            j["classes"][cls]["fields"][fieldName]["type"] = field.type;
        }

        for (const auto& [fnName, fn] : info.functions) {
            j["classes"][cls]["functions"][fnName]["address"] = fn.address;
            j["classes"][cls]["functions"][fnName]["signature"] = fn.signature;
        }
    }

    for (const auto& [st, info] : data.structs) {
        for (const auto& [fieldName, field] : info.fields) {
            j["structs"][st]["fields"][fieldName]["offset"] = field.offset;
            j["structs"][st]["fields"][fieldName]["type"] = field.type;
        }

        for (const auto& [fnName, fn] : info.functions) {
            j["structs"][st]["functions"][fnName]["address"] = fn.address;
            j["structs"][st]["functions"][fnName]["signature"] = fn.signature;
        }
    }

    for (const auto& [enumName, enumInfo] : data.enums) {
        for (const auto& [name, value] : enumInfo.values) {
            j["enums"][enumName][name] = value;
        }
    }

    WriteJsonFile(j, path);
}

json LoadJson(const std::string& path) {
    std::ifstream file(path);
    json j;
    if (file.is_open()) {
        file >> j;
    }
    return j;
}

std::size_t GenerateJsonFiles(const json& j, const std::string& outputDir) {
    fs::create_directories(outputDir);
    std::size_t count = 0;

    json offsets;
    offsets["game"] = j.value("game", "");
    offsets["offsets"] = j.value("offsets", json::object());
    if (WriteJsonFile(offsets, outputDir + "/offsets.json")) ++count;

    json classes;
    classes["game"] = j.value("game", "");
    classes["classes"] = j.value("classes", json::object());
    if (WriteJsonFile(classes, outputDir + "/classes.json")) ++count;

    json structs;
    structs["game"] = j.value("game", "");
    structs["structs"] = j.value("structs", json::object());
    if (WriteJsonFile(structs, outputDir + "/structs.json")) ++count;

    json enums;
    enums["game"] = j.value("game", "");
    enums["enums"] = j.value("enums", json::object());
    if (WriteJsonFile(enums, outputDir + "/enums.json")) ++count;

    json functions;
    functions["game"] = j.value("game", "");
    functions["classes"] = json::object();
    functions["structs"] = json::object();

    if (j.contains("classes")) {
        for (auto& [className, classVal] : j["classes"].items()) {
            if (classVal.contains("functions")) {
                functions["classes"][className]["functions"] = classVal["functions"];
            }
        }
    }

    if (j.contains("structs")) {
        for (auto& [structName, structVal] : j["structs"].items()) {
            if (structVal.contains("functions")) {
                functions["structs"][structName]["functions"] = structVal["functions"];
            }
        }
    }

    if (WriteJsonFile(functions, outputDir + "/functions.json")) ++count;

    return count;
}