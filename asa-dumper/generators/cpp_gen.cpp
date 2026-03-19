#include "cpp_gen.hpp"
#include <fstream>
#include <filesystem>
#include <cctype>
#include <string>
#include <iomanip>

namespace fs = std::filesystem;

static std::string SanitizeIdentifier(const std::string& name) {
    std::string out;
    out.reserve(name.size() + 1);

    if (name.empty() || !(std::isalpha((unsigned char)name[0]) || name[0] == '_')) {
        out.push_back('_');
    }

    for (char c : name) {
        if (std::isalnum((unsigned char)c) || c == '_') {
            out.push_back(c);
        }
        else {
            out.push_back('_');
        }
    }

    return out;
}

static bool WriteOffsetsHPP(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "#pragma once\n";
    out << "#include <cstdint>\n\n";
    out << "namespace offsets {\n";

    if (j.contains("offsets")) {
        for (auto& [name, val] : j["offsets"].items()) {
            out << "    constexpr uintptr_t " << SanitizeIdentifier(name)
                << " = 0x" << std::hex << std::uppercase
                << val.get<uint64_t>() << ";\n";
        }
    }

    out << "}\n";
    return true;
}

static bool WriteClassesHPP(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "#pragma once\n";
    out << "#include <cstdint>\n\n";
    out << "namespace classes {\n";

    if (j.contains("classes")) {
        for (auto& [className, classVal] : j["classes"].items()) {
            out << "    namespace " << SanitizeIdentifier(className) << " {\n";

            if (classVal.contains("fields")) {
                out << "        namespace fields {\n";
                for (auto& [fieldName, fieldVal] : classVal["fields"].items()) {
                    out << "            constexpr uint32_t " << SanitizeIdentifier(fieldName)
                        << " = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
                out << "        }\n";
            }

            out << "    }\n";
        }
    }

    out << "}\n";
    return true;
}

static bool WriteStructsHPP(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "#pragma once\n";
    out << "#include <cstdint>\n\n";
    out << "namespace structs_dump {\n";

    if (j.contains("structs")) {
        for (auto& [structName, structVal] : j["structs"].items()) {
            out << "    namespace " << SanitizeIdentifier(structName) << " {\n";

            if (structVal.contains("fields")) {
                out << "        namespace fields {\n";
                for (auto& [fieldName, fieldVal] : structVal["fields"].items()) {
                    out << "            constexpr uint32_t " << SanitizeIdentifier(fieldName)
                        << " = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
                out << "        }\n";
            }

            out << "    }\n";
        }
    }

    out << "}\n";
    return true;
}

static bool WriteEnumsHPP(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "#pragma once\n";
    out << "#include <cstdint>\n\n";
    out << "namespace enums {\n";

    if (j.contains("enums")) {
        for (auto& [enumName, enumVal] : j["enums"].items()) {
            out << "    enum class " << SanitizeIdentifier(enumName) << " {\n";

            bool first = true;
            for (auto& [entryName, entryVal] : enumVal.items()) {
                if (!first) out << ",\n";
                out << "        " << SanitizeIdentifier(entryName)
                    << " = " << entryVal.get<int64_t>();
                first = false;
            }

            out << "\n    };\n";
        }
    }

    out << "}\n";
    return true;
}

static bool WriteFunctionsHPP(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "#pragma once\n";
    out << "#include <cstdint>\n\n";
    out << "namespace functions {\n";

    if (j.contains("classes")) {
        out << "    namespace classes {\n";
        for (auto& [className, classVal] : j["classes"].items()) {
            if (!classVal.contains("functions")) continue;

            out << "        namespace " << SanitizeIdentifier(className) << " {\n";
            for (auto& [fnName, fnVal] : classVal["functions"].items()) {
                out << "            constexpr uintptr_t " << SanitizeIdentifier(fnName)
                    << " = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "        }\n";
        }
        out << "    }\n";
    }

    if (j.contains("structs")) {
        out << "    namespace structs_dump {\n";
        for (auto& [structName, structVal] : j["structs"].items()) {
            if (!structVal.contains("functions")) continue;

            out << "        namespace " << SanitizeIdentifier(structName) << " {\n";
            for (auto& [fnName, fnVal] : structVal["functions"].items()) {
                out << "            constexpr uintptr_t " << SanitizeIdentifier(fnName)
                    << " = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "        }\n";
        }
        out << "    }\n";
    }

    out << "}\n";
    return true;
}

std::size_t GenerateHPPFiles(const json& j, const std::string& outputDir) {
    fs::create_directories(outputDir);

    std::size_t count = 0;
    if (WriteOffsetsHPP(j, outputDir + "/offsets.hpp")) ++count;
    if (WriteClassesHPP(j, outputDir + "/classes.hpp")) ++count;
    if (WriteStructsHPP(j, outputDir + "/structs.hpp")) ++count;
    if (WriteEnumsHPP(j, outputDir + "/enums.hpp")) ++count;
    if (WriteFunctionsHPP(j, outputDir + "/functions.hpp")) ++count;

    return count;
}