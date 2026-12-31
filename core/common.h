#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>

enum class LogFormat {
    Unknown,
    Common,
    Combined
};

inline const char* LogFormatToString(LogFormat format) {
    switch (format) {
        case LogFormat::Common: return "Common";
        case LogFormat::Combined: return "Combined";
        default: return "Unknown";
    }
}

enum class LogSource {
    Unspecified,
    Apache,
    Nginx
};

inline const char* LogSourceToString(LogSource source) {
    switch (source) {
        case LogSource::Apache: return "Apache";
        case LogSource::Nginx: return "Nginx";
        default: return "Unspecified";
    }
}

enum class AnalysisStatus {
    Ok,
    FileNotFound,
    OpenError,
    ReadError,
    EmptyFile,
    InvalidLogs
};

using Count = std::uint64_t;
using Counts = std::unordered_map<std::string, Count>;

struct LogInformation {
    std::string ip;
    std::string time;
    std::string operation;
    std::string url;
    std::string http_version;
    int status = 0;
    std::optional<std::uint64_t> answer_size;
    std::int64_t timestamp = 0;  // Seconds since the Unix epoch, in UTC.
    bool parse_success = false;
    LogFormat format = LogFormat::Unknown;
};

struct AnalysisOptions {
    LogSource source = LogSource::Unspecified;
    std::optional<int> status;
    std::string ip;
    std::optional<std::int64_t> from;
    std::optional<std::int64_t> to;
};

struct AnalysisResult {
    Counts error_counts;
    Counts ip;
    Counts time_distribution;
    std::unordered_map<LogFormat, Count> format_counts;
    Count total_processed = 0;
    Count failed_parses = 0;
    Count successful_requests = 0;
    Count error_requests = 0;
    Count filtered_out = 0;
    AnalysisStatus status = AnalysisStatus::Ok;
    LogSource source = LogSource::Unspecified;
};
