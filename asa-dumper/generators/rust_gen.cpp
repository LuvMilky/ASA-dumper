#include "rust_gen.hpp"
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

static bool WriteOffsetsRust(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "pub mod offsets {\n";
    if (j.contains("offsets")) {
        for (auto& [name, val] : j["offsets"].items()) {
            out << "    pub const " << SanitizeIdentifier(name)
                << ": usize = 0x" << std::hex << std::uppercase
                << val.get<uint64_t>() << ";\n";
        }
    }
    out << "}\n";
    return true;
}

static bool WriteClassesRust(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "pub mod classes {\n";
    if (j.contains("classes")) {
        for (auto& [className, classVal] : j["classes"].items()) {
            out << "    pub mod " << SanitizeIdentifier(className) << " {\n";
            out << "        pub mod fields {\n";

            if (classVal.contains("fields")) {
                for (auto& [fieldName, fieldVal] : classVal["fields"].items()) {
                    out << "            pub const " << SanitizeIdentifier(fieldName)
                        << ": u32 = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
            }

            out << "        }\n";
            out << "    }\n";
        }
    }
    out << "}\n";
    return true;
}

static bool WriteStructsRust(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "pub mod structs_dump {\n";
    if (j.contains("structs")) {
        for (auto& [structName, structVal] : j["structs"].items()) {
            out << "    pub mod " << SanitizeIdentifier(structName) << " {\n";
            out << "        pub mod fields {\n";

            if (structVal.contains("fields")) {
                for (auto& [fieldName, fieldVal] : structVal["fields"].items()) {
                    out << "            pub const " << SanitizeIdentifier(fieldName)
                        << ": u32 = 0x" << std::hex << std::uppercase
                        << fieldVal["offset"].get<uint32_t>() << ";\n";
                }
            }

            out << "        }\n";
            out << "    }\n";
        }
    }
    out << "}\n";
    return true;
}

static bool WriteEnumsRust(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    if (j.contains("enums")) {
        for (auto& [enumName, enumVal] : j["enums"].items()) {
            out << "#[repr(i64)]\n";
            out << "pub enum " << SanitizeIdentifier(enumName) << " {\n";
            for (auto& [entryName, entryVal] : enumVal.items()) {
                out << "    " << SanitizeIdentifier(entryName)
                    << " = " << entryVal.get<int64_t>() << ",\n";
            }
            out << "}\n\n";
        }
    }

    return true;
}

static bool WriteFunctionsRust(const json& j, const std::string& path) {
    std::ofstream out(path);
    if (!out.is_open()) return false;

    out << "pub mod functions {\n";

    if (j.contains("classes")) {
        out << "    pub mod classes {\n";
        for (auto& [className, classVal] : j["classes"].items()) {
            if (!classVal.contains("functions")) continue;

            out << "        pub mod " << SanitizeIdentifier(className) << " {\n";
            for (auto& [fnName, fnVal] : classVal["functions"].items()) {
                out << "            pub const " << SanitizeIdentifier(fnName)
                    << ": usize = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "        }\n";
        }
        out << "    }\n";
    }

    if (j.contains("structs")) {
        out << "    pub mod structs_dump {\n";
        for (auto& [structName, structVal] : j["structs"].items()) {
            if (!structVal.contains("functions")) continue;

            out << "        pub mod " << SanitizeIdentifier(structName) << " {\n";
            for (auto& [fnName, fnVal] : structVal["functions"].items()) {
                out << "            pub const " << SanitizeIdentifier(fnName)
                    << ": usize = 0x" << std::hex << std::uppercase
                    << fnVal["address"].get<uint64_t>() << ";\n";
            }
            out << "        }\n";
        }
        out << "    }\n";
    }

    out << "}\n";
    return true;
}

std::size_t GenerateRustFiles(const json& j, const std::string& outputDir) {
    fs::create_directories(outputDir);

    std::size_t count = 0;
    if (WriteOffsetsRust(j, outputDir + "/offsets.rs")) ++count;
    if (WriteClassesRust(j, outputDir + "/classes.rs")) ++count;
    if (WriteStructsRust(j, outputDir + "/structs.rs")) ++count;
    if (WriteEnumsRust(j, outputDir + "/enums.rs")) ++count;
    if (WriteFunctionsRust(j, outputDir + "/functions.rs")) ++count;

    return count;
}