#include "cs_gen.hpp"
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

static bool WriteOffsetsCS(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "namespace Generated {\n";
    out << "    public static class Offsets {\n";

    if (j.contains("offsets")) {
        for (auto& [name, val] : j["offsets"].items()) {
            out << "        public const ulong " << SanitizeIdentifier(name)
                << " = 0x" << std::hex << std::uppercase
                << val.get<uint64_t>() << ";\n";
        }
    }

    out << "    }\n";
    out << "}\n";
    return true;
}

static bool WriteClassesCS(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "namespace Generated {\n";
    out << "    public static class Classes {\n";

    if (j.contains("classes")) {
        for (auto& [className, classVal] : j["classes"].items()) {
            out << "        public static class " << SanitizeIdentifier(className) << " {\n";
            out << "            public static class Fields {\n";

            if (classVal.contains("fields")) {
                for (auto& [fieldName, fieldVal] : classVal["fields"].items()) {
                    out << "                public const uint " << SanitizeIdentifier(fieldName)
                        << " = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
            }

            out << "            }\n";
            out << "        }\n";
        }
    }

    out << "    }\n";
    out << "}\n";
    return true;
}

static bool WriteStructsCS(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "namespace Generated {\n";
    out << "    public static class Structs {\n";

    if (j.contains("structs")) {
        for (auto& [structName, structVal] : j["structs"].items()) {
            out << "        public static class " << SanitizeIdentifier(structName) << " {\n";
            out << "            public static class Fields {\n";

            if (structVal.contains("fields")) {
                for (auto& [fieldName, fieldVal] : structVal["fields"].items()) {
                    out << "                public const uint " << SanitizeIdentifier(fieldName)
                        << " = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
            }

            out << "            }\n";
            out << "        }\n";
        }
    }

    out << "    }\n";
    out << "}\n";
    return true;
}

static bool WriteEnumsCS(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "namespace Generated {\n";

    if (j.contains("enums")) {
        for (auto& [enumName, enumVal] : j["enums"].items()) {
            out << "    public enum " << SanitizeIdentifier(enumName) << " {\n";

            bool first = true;
            for (auto& [entryName, entryVal] : enumVal.items()) {
                if (!first) out << ",\n";
                out << "        " << SanitizeIdentifier(entryName)
                    << " = " << entryVal.get<int64_t>();
                first = false;
            }

            out << "\n    }\n\n";
        }
    }

    out << "}\n";
    return true;
}

static bool WriteFunctionsCS(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "namespace Generated {\n";
    out << "    public static class Functions {\n";

    if (j.contains("classes")) {
        out << "        public static class Classes {\n";
        for (auto& [className, classVal] : j["classes"].items()) {
            if (!classVal.contains("functions")) continue;

            out << "            public static class " << SanitizeIdentifier(className) << " {\n";
            for (auto& [fnName, fnVal] : classVal["functions"].items()) {
                out << "                public const ulong " << SanitizeIdentifier(fnName)
                    << " = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "            }\n";
        }
        out << "        }\n";
    }

    if (j.contains("structs")) {
        out << "        public static class Structs {\n";
        for (auto& [structName, structVal] : j["structs"].items()) {
            if (!structVal.contains("functions")) continue;

            out << "            public static class " << SanitizeIdentifier(structName) << " {\n";
            for (auto& [fnName, fnVal] : structVal["functions"].items()) {
                out << "                public const ulong " << SanitizeIdentifier(fnName)
                    << " = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "            }\n";
        }
        out << "        }\n";
    }

    out << "    }\n";
    out << "}\n";
    return true;
}

std::size_t GenerateCSFiles(const json& j, const std::string& outputDir) {
    fs::create_directories(outputDir);

    std::size_t count = 0;
    if (WriteOffsetsCS(j, outputDir + "/offsets.cs")) ++count;
    if (WriteClassesCS(j, outputDir + "/classes.cs")) ++count;
    if (WriteStructsCS(j, outputDir + "/structs.cs")) ++count;
    if (WriteEnumsCS(j, outputDir + "/enums.cs")) ++count;
    if (WriteFunctionsCS(j, outputDir + "/functions.cs")) ++count;

    return count;
}