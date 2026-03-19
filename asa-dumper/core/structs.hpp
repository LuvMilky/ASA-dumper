#pragma once
#include <string>
#include <unordered_map>
#include <cstdint>

struct FieldInfo {
    uint32_t offset = 0;
    std::string type;
};

struct FunctionInfo {
    uintptr_t address = 0;
    std::string signature;
};

struct EnumInfo {
    std::unordered_map<std::string, int64_t> values;
};

struct TypeInfo {
    std::unordered_map<std::string, FieldInfo> fields;
    std::unordered_map<std::string, FunctionInfo> functions;
};

struct DumpResult {
    std::unordered_map<std::string, uintptr_t> globals;
    std::unordered_map<std::string, TypeInfo> classes;
    std::unordered_map<std::string, TypeInfo> structs;
    std::unordered_map<std::string, EnumInfo> enums;
};