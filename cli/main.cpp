#include "../core/analyzer.h"
#include "../core/timestamp.h"
#include "reporter.h"

#include <charconv>
#include <iostream>
#include <string_view>
#include <utility>

namespace {
void PrintUsage(std::ostream& output) {
    output << "Usage: log-analyzer-cli [options] [path]\n"
           << "  --source apache|nginx    Label the source of this file\n"
           << "  --status CODE            Include one HTTP status (100–599)\n"
           << "  --ip ADDRESS             Match the client field exactly\n"
           << "  --from YYYY-MM-DDTHH:MM:SSZ  Include this UTC instant and later\n"
           << "  --to YYYY-MM-DDTHH:MM:SSZ    Include instants before this UTC limit\n"
           << "  --json                   Write a JSON report to stdout\n"
           << "  --help                   Show this help\n"
           << "  --                       Treat the remaining argument as a path\n";
}

int ArgumentError(std::string_view message) {
    std::cerr << message << '\n';
    PrintUsage(std::cerr);
    return 2;
}

int FileError(const AnalysisResult& result, const std::string& path) {
    switch (result.status) {
        case AnalysisStatus::FileNotFound:
            std::cerr << "File not found";
            break;
        case AnalysisStatus::OpenError:
            std::cerr << "Cannot open a regular log file";
            break;
        case AnalysisStatus::ReadError:
            std::cerr << "Error reading log file";
            break;
        case AnalysisStatus::EmptyFile:
            std::cerr << "Log file is empty";
            break;
        case AnalysisStatus::InvalidLogs:
            std::cerr << "No valid access log entries (" << result.failed_parses << " invalid lines)";
            break;
        case AnalysisStatus::Ok:
            return 0;
    }
    std::cerr << ": " << path << '\n';
    return 1;
}
}

int main(int argc, char* argv[]) {
    AnalysisOptions options;
    std::optional<std::string> path;
    bool json = false;
    bool positional_only = false;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument = argv[i];
        if (positional_only || argument.empty() || argument.front() != '-') {
            if (path) {
                return ArgumentError("Expected one log file path");
            }
            path = argument;
        } else if (argument == "--") {
            positional_only = true;
        } else if (argument == "--help") {
            PrintUsage(std::cout);
            return 0;
        } else if (argument == "--json") {
            json = true;
        } else if (argument == "--source" || argument == "--status" ||
                   argument == "--ip" || argument == "--from" || argument == "--to") {
            if (++i == argc) {
                return ArgumentError("Missing value for " + std::string(argument));
            }
            const std::string_view value = argv[i];
            if (argument == "--source") {
                if (value == "apache") {
                    options.source = LogSource::Apache;
                } else if (value == "nginx") {
                    options.source = LogSource::Nginx;
                } else {
                    return ArgumentError("--source expects apache or nginx");
                }
            } else if (argument == "--status") {
                int status = 0;
                const auto end = value.data() + value.size();
                const auto parsed = std::from_chars(value.data(), end, status);
                if (value.size() != 3 || parsed.ec != std::errc{} || parsed.ptr != end ||
                    status < 100 || status > 599) {
                    return ArgumentError("--status expects a code between 100 and 599");
                }
                options.status = status;
            } else if (argument == "--ip") {
                if (value.empty() || value.front() == '-') {
                    return ArgumentError("--ip expects a client address");
                }
                options.ip = value;
            } else {
                const auto time = ParseUtcTimestamp(value);
                if (!time) {
                    return ArgumentError("Expected a UTC timestamp in YYYY-MM-DDTHH:MM:SSZ format");
                }
                if (argument == "--from") {
                    options.from = time;
                } else {
                    options.to = time;
                }
            }
        } else {
            return ArgumentError("Unknown argument: " + std::string(argument));
        }
    }

    if (options.from && options.to && *options.from >= *options.to) {
        return ArgumentError("--from must precede --to");
    }
    if (!path) {
        std::cerr << "Enter log file path:\n";
        std::string input;
        if (!std::getline(std::cin, input) || input.empty()) {
            return ArgumentError("A log file path is required");
        }
        path = std::move(input);
    }

    const auto result = Analyzer{}.analyze(*path, options);
    if (result.status != AnalysisStatus::Ok) {
        return FileError(result, *path);
    }

    const Reporter reporter;
    std::cout << (json ? reporter.GenerateJsonReport(result) : reporter.GenerateTextReport(result));
    return std::cout ? 0 : 1;
}
