#include "analyzer.h"

#include "parser.h"
#include "reader.h"
#include "statistics.h"

#include <filesystem>

namespace {
bool Matches(const LogInformation& data, const AnalysisOptions& options) {
    return (!options.status || data.status == *options.status) &&
           (options.ip.empty() || data.ip == options.ip) &&
           (!options.from || data.timestamp >= *options.from) &&
           (!options.to || data.timestamp < *options.to);
}

AnalysisStatus OpenError(const std::error_code& error, std::filesystem::file_status file) {
    if (error == std::errc::no_such_file_or_directory ||
        error == std::errc::not_a_directory ||
        file.type() == std::filesystem::file_type::not_found) {
        return AnalysisStatus::FileNotFound;
    }
    return AnalysisStatus::OpenError;
}
}

AnalysisResult Analyzer::analyze(const std::string& path, const AnalysisOptions& options) const {
    AnalysisResult result;
    result.source = options.source;

    std::error_code error;
    const auto file = std::filesystem::status(path, error);
    if (error || !std::filesystem::is_regular_file(file)) {
        result.status = OpenError(error, file);
        return result;
    }

    Reader reader;
    if (!reader.OpenFile(path)) {
        const auto current_file = std::filesystem::status(path, error);
        result.status = OpenError(error, current_file);
        return result;
    }

    const Parser parser;
    Statistics statistics;
    std::string line;
    while (reader.ReadLine(line)) {
        const auto data = parser.Parse(line);
        if (data.parse_success && !Matches(data, options)) {
            ++result.filtered_out;
        } else {
            statistics.Process(data, result);
        }
    }

    if (reader.ReadFailed()) {
        result.status = AnalysisStatus::ReadError;
    } else if (result.total_processed == 0 && result.filtered_out == 0) {
        result.status = result.failed_parses == 0 ? AnalysisStatus::EmptyFile : AnalysisStatus::InvalidLogs;
    }
    return result;
}
