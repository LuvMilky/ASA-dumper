#include <iostream>
#include <filesystem>
#include <vector>
#include <string>
#include <chrono>
#include <fstream>
#include <sstream>
#include <conio.h>
#include <windows.h>
#include <shellapi.h>

#include "external/json.hpp"
#include "core/scanner.hpp"
#include "generators/json_exporter.hpp"
#include "generators/cpp_gen.hpp"
#include "generators/cs_gen.hpp"
#include "generators/rust_gen.hpp"

namespace fs = std::filesystem;
using json = nlohmann::json;

struct AppConfig {
    std::string app_name = "Ark Survival Ascended Dumper";
    std::string version = "v1.1 Open Source Code";
    std::string issues_text = "Any issues, please refer to the github and inform the creator to fix the issue";

    std::string output_dir = "output";
    bool pause_on_replace = true;
    bool pause_on_exit = true;
    bool colored_output = true;
    bool per_file_logs = true;
    bool show_timing = true;
    bool auto_open_output_folder = true;
    bool export_log_file = true;

    bool generate_json = true;
    bool generate_hpp = true;
    bool generate_cs = true;
    bool generate_rs = true;
};

enum class ConsoleColor {
    Default = 7,
    Green = 10,
    Red = 12,
    Yellow = 14,
    Cyan = 11,
    White = 15
};

static std::ostringstream g_LogBuffer;

// ---------------- Logging helpers ----------------
static void AppendLogLine(const std::string& text) {
    g_LogBuffer << text << '\n';
}

static void CreateDefaultConfig(const std::string& path) {
    json j;

    j["app_name"] = "Ark Survival Ascended Dumper";
    j["version"] = "v1.1 Open Source Code";
    j["issues_text"] = "Any issues, please refer to the github and inform the creator to fix the issue";

    j["output_dir"] = "output";
    j["pause_on_replace"] = true;
    j["pause_on_exit"] = true;
    j["colored_output"] = true;
    j["per_file_logs"] = true;
    j["show_timing"] = true;
    j["auto_open_output_folder"] = true;
    j["export_log_file"] = true;

    j["generate_json"] = true;
    j["generate_hpp"] = true;
    j["generate_cs"] = true;
    j["generate_rs"] = true;

    std::ofstream out(path);
    if (out.is_open()) {
        out << j.dump(4);
    }
}

static AppConfig LoadConfig(const std::string& path) {
    AppConfig cfg;

    if (!fs::exists(path)) {
        CreateDefaultConfig(path);
        std::cout << "[+] Default config.json created\n\n";
        AppendLogLine("[+] Default config.json created");
    }

    std::ifstream file(path);
    if (!file.is_open()) {
        AppendLogLine("[!] Failed to open config.json, using defaults");
        return cfg;
    }

    try {
        json j;
        file >> j;

        cfg.app_name = j.value("app_name", cfg.app_name);
        cfg.version = j.value("version", cfg.version);
        cfg.issues_text = j.value("issues_text", cfg.issues_text);

        cfg.output_dir = j.value("output_dir", cfg.output_dir);
        cfg.pause_on_replace = j.value("pause_on_replace", cfg.pause_on_replace);
        cfg.pause_on_exit = j.value("pause_on_exit", cfg.pause_on_exit);
        cfg.colored_output = j.value("colored_output", cfg.colored_output);
        cfg.per_file_logs = j.value("per_file_logs", cfg.per_file_logs);
        cfg.show_timing = j.value("show_timing", cfg.show_timing);
        cfg.auto_open_output_folder = j.value("auto_open_output_folder", cfg.auto_open_output_folder);
        cfg.export_log_file = j.value("export_log_file", cfg.export_log_file);

        cfg.generate_json = j.value("generate_json", cfg.generate_json);
        cfg.generate_hpp = j.value("generate_hpp", cfg.generate_hpp);
        cfg.generate_cs = j.value("generate_cs", cfg.generate_cs);
        cfg.generate_rs = j.value("generate_rs", cfg.generate_rs);

        AppendLogLine("[+] config.json loaded successfully");
    }
    catch (...) {
        std::cout << "[-] Invalid config.json, using defaults\n";
        AppendLogLine("[-] Invalid config.json, using defaults");
    }

    return cfg;
}

static void SetColor(ConsoleColor color, bool enabled) {
    if (!enabled) return;
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), static_cast<WORD>(color));
}

static void PrintColored(const std::string& text, ConsoleColor color, bool enabled, bool newline = true) {
    SetColor(color, enabled);
    if (newline) {
        std::cout << text << '\n';
    }
    else {
        std::cout << text;
    }
    SetColor(ConsoleColor::Default, enabled);

    AppendLogLine(text);
}

static void PrintBanner(const AppConfig& cfg) {
    PrintColored("** " + cfg.app_name + " **", ConsoleColor::Cyan, cfg.colored_output);
    PrintColored("** " + cfg.version + "**", ConsoleColor::Cyan, cfg.colored_output);
    PrintColored("**" + cfg.issues_text + "**", ConsoleColor::Yellow, cfg.colored_output);
    std::cout << '\n';
    AppendLogLine("");
}

static std::vector<std::string> BuildExpectedFiles(const AppConfig& cfg) {
    std::vector<std::string> files;

    files.push_back(cfg.output_dir + "/dump.json");

    if (cfg.generate_json) {
        files.push_back(cfg.output_dir + "/offsets.json");
        files.push_back(cfg.output_dir + "/classes.json");
        files.push_back(cfg.output_dir + "/structs.json");
        files.push_back(cfg.output_dir + "/enums.json");
        files.push_back(cfg.output_dir + "/functions.json");
    }

    if (cfg.generate_hpp) {
        files.push_back(cfg.output_dir + "/offsets.hpp");
        files.push_back(cfg.output_dir + "/classes.hpp");
        files.push_back(cfg.output_dir + "/structs.hpp");
        files.push_back(cfg.output_dir + "/enums.hpp");
        files.push_back(cfg.output_dir + "/functions.hpp");
    }

    if (cfg.generate_cs) {
        files.push_back(cfg.output_dir + "/offsets.cs");
        files.push_back(cfg.output_dir + "/classes.cs");
        files.push_back(cfg.output_dir + "/structs.cs");
        files.push_back(cfg.output_dir + "/enums.cs");
        files.push_back(cfg.output_dir + "/functions.cs");
    }

    if (cfg.generate_rs) {
        files.push_back(cfg.output_dir + "/offsets.rs");
        files.push_back(cfg.output_dir + "/classes.rs");
        files.push_back(cfg.output_dir + "/structs.rs");
        files.push_back(cfg.output_dir + "/enums.rs");
        files.push_back(cfg.output_dir + "/functions.rs");
    }

    return files;
}

static bool AnyOutputFilesExist(const std::vector<std::string>& files) {
    for (const auto& file : files) {
        if (fs::exists(file)) {
            return true;
        }
    }
    return false;
}

static void WaitForProceed(const AppConfig& cfg) {
    const std::string msg = "** Output files will be replaced, type any key to proceed **";
    SetColor(ConsoleColor::Red, cfg.colored_output);
    std::cout << msg;
    SetColor(ConsoleColor::Default, cfg.colored_output);
    AppendLogLine(msg);
    _getch();
    std::cout << "\n\n";
    AppendLogLine("");
}

static void LogStepStart(const std::string& step, const AppConfig& cfg) {
    PrintColored("[*] " + step, ConsoleColor::Cyan, cfg.colored_output);
}

static void LogSuccess(const std::string& text, const AppConfig& cfg) {
    PrintColored("[+] " + text, ConsoleColor::Green, cfg.colored_output);
}

static void LogWarning(const std::string& text, const AppConfig& cfg) {
    PrintColored("[!] " + text, ConsoleColor::Yellow, cfg.colored_output);
}

static void LogError(const std::string& text, const AppConfig& cfg) {
    PrintColored("[-] " + text, ConsoleColor::Red, cfg.colored_output);
}

static void LogGeneratedFiles(const std::vector<std::string>& files, const AppConfig& cfg) {
    if (!cfg.per_file_logs) return;

    for (const auto& file : files) {
        if (fs::exists(file)) {
            LogSuccess("Created: " + file, cfg);
        }
        else {
            LogWarning("Missing: " + file, cfg);
        }
    }
}

static void LogTiming(const std::string& label, long long ms, const AppConfig& cfg) {
    if (!cfg.show_timing) return;
    LogSuccess(label + " completed in " + std::to_string(ms) + " ms", cfg);
}

static bool ExportLogFile(const std::string& outputDir) {
    const std::string logPath = outputDir + "/log.txt";
    std::ofstream out(logPath);
    if (!out.is_open()) {
        return false;
    }
    out << g_LogBuffer.str();
    return true;
}

static void OpenOutputFolder(const std::string& outputDir) {
    std::string fullPath;
    try {
        fullPath = fs::absolute(outputDir).string();
    }
    catch (...) {
        fullPath = outputDir;
    }

    ShellExecuteA(nullptr, "open", fullPath.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

int main() {
    using clock = std::chrono::high_resolution_clock;

    const auto totalStart = clock::now();
    const AppConfig cfg = LoadConfig("config.json");

    PrintBanner(cfg);

    try {
        fs::create_directories(cfg.output_dir);

        const std::vector<std::string> expectedFiles = BuildExpectedFiles(cfg);

        if (AnyOutputFilesExist(expectedFiles) && cfg.pause_on_replace) {
            WaitForProceed(cfg);
        }

        const auto dumpStart = clock::now();
        LogStepStart("Dumping data...", cfg);
        auto data = DumpOffsets();
        const auto dumpEnd = clock::now();
        LogTiming("Dump", std::chrono::duration_cast<std::chrono::milliseconds>(dumpEnd - dumpStart).count(), cfg);

        const std::string dumpPath = cfg.output_dir + "/dump.json";

        const auto saveStart = clock::now();
        LogStepStart("Saving master JSON...", cfg);
        SaveToJson(data, dumpPath);
        const auto saveEnd = clock::now();

        if (fs::exists(dumpPath)) {
            LogSuccess("Created: " + dumpPath, cfg);
        }
        else {
            LogError("Failed: " + dumpPath, cfg);
        }
        LogTiming("Master JSON save", std::chrono::duration_cast<std::chrono::milliseconds>(saveEnd - saveStart).count(), cfg);

        const auto loadStart = clock::now();
        LogStepStart("Loading master JSON...", cfg);
        auto j = LoadJson(dumpPath);
        const auto loadEnd = clock::now();
        LogTiming("Master JSON load", std::chrono::duration_cast<std::chrono::milliseconds>(loadEnd - loadStart).count(), cfg);

        std::size_t filesCreated = fs::exists(dumpPath) ? 1 : 0;

        if (cfg.generate_json) {
            const std::vector<std::string> files = {
                cfg.output_dir + "/offsets.json",
                cfg.output_dir + "/classes.json",
                cfg.output_dir + "/structs.json",
                cfg.output_dir + "/enums.json",
                cfg.output_dir + "/functions.json"
            };

            const auto start = clock::now();
            LogStepStart("Generating JSON files...", cfg);
            filesCreated += GenerateJsonFiles(j, cfg.output_dir);
            const auto end = clock::now();

            LogGeneratedFiles(files, cfg);
            LogTiming("JSON generation", std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(), cfg);
        }

        if (cfg.generate_hpp) {
            const std::vector<std::string> files = {
                cfg.output_dir + "/offsets.hpp",
                cfg.output_dir + "/classes.hpp",
                cfg.output_dir + "/structs.hpp",
                cfg.output_dir + "/enums.hpp",
                cfg.output_dir + "/functions.hpp"
            };

            const auto start = clock::now();
            LogStepStart("Generating C++ header files...", cfg);
            filesCreated += GenerateHPPFiles(j, cfg.output_dir);
            const auto end = clock::now();

            LogGeneratedFiles(files, cfg);
            LogTiming("C++ header generation", std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(), cfg);
        }

        if (cfg.generate_cs) {
            const std::vector<std::string> files = {
                cfg.output_dir + "/offsets.cs",
                cfg.output_dir + "/classes.cs",
                cfg.output_dir + "/structs.cs",
                cfg.output_dir + "/enums.cs",
                cfg.output_dir + "/functions.cs"
            };

            const auto start = clock::now();
            LogStepStart("Generating C# files...", cfg);
            filesCreated += GenerateCSFiles(j, cfg.output_dir);
            const auto end = clock::now();

            LogGeneratedFiles(files, cfg);
            LogTiming("C# generation", std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(), cfg);
        }

        if (cfg.generate_rs) {
            const std::vector<std::string> files = {
                cfg.output_dir + "/offsets.rs",
                cfg.output_dir + "/classes.rs",
                cfg.output_dir + "/structs.rs",
                cfg.output_dir + "/enums.rs",
                cfg.output_dir + "/functions.rs"
            };

            const auto start = clock::now();
            LogStepStart("Generating Rust files...", cfg);
            filesCreated += GenerateRustFiles(j, cfg.output_dir);
            const auto end = clock::now();

            LogGeneratedFiles(files, cfg);
            LogTiming("Rust generation", std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count(), cfg);
        }

        if (cfg.export_log_file) {
            if (ExportLogFile(cfg.output_dir)) {
                LogSuccess("Created: " + cfg.output_dir + "/log.txt", cfg);
                ++filesCreated;
            }
            else {
                LogError("Failed to create: " + cfg.output_dir + "/log.txt", cfg);
            }
        }

        std::cout << '\n';
        PrintColored("** " + std::to_string(filesCreated) +
            " files have been created in \"" + cfg.output_dir + "\" **",
            ConsoleColor::Green, cfg.colored_output);

        if (cfg.show_timing) {
            const auto totalEnd = clock::now();
            const auto totalMs = std::chrono::duration_cast<std::chrono::milliseconds>(totalEnd - totalStart).count();
            PrintColored("[+] Total execution time: " + std::to_string(totalMs) + " ms",
                ConsoleColor::White, cfg.colored_output);
        }

        if (cfg.auto_open_output_folder) {
            LogSuccess("Opening output folder...", cfg);
            OpenOutputFolder(cfg.output_dir);
        }
    }
    catch (const std::exception& ex) {
        std::cout << '\n';
        LogError(std::string("Unhandled exception: ") + ex.what(), cfg);

        if (cfg.export_log_file) {
            fs::create_directories(cfg.output_dir);
            ExportLogFile(cfg.output_dir);
        }

        if (cfg.pause_on_exit) {
            std::cout << "\nPress any key to exit...";
            _getch();
        }
        return 1;
    }
    catch (...) {
        std::cout << '\n';
        LogError("Unhandled unknown exception.", cfg);

        if (cfg.export_log_file) {
            fs::create_directories(cfg.output_dir);
            ExportLogFile(cfg.output_dir);
        }

        if (cfg.pause_on_exit) {
            std::cout << "\nPress any key to exit...";
            _getch();
        }
        return 1;
    }

    if (cfg.pause_on_exit) {
        std::cout << "\nPress any key to exit...";
        _getch();
    }

    return 0;
}