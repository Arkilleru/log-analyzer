#include "reporter.h"

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <vector>

namespace {
using Rows = std::vector<std::pair<std::string, Count>>;

Rows SortedByCount(const Counts& counts) {
    Rows rows(counts.begin(), counts.end());
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first;
    });
    return rows;
}

Rows Formats(const AnalysisResult& data) {
    Rows rows;
    for (const auto& [format, count] : data.format_counts) {
        rows.emplace_back(LogFormatToString(format), count);
    }
    std::sort(rows.begin(), rows.end());
    return rows;
}

void WriteRows(std::ostream& output, const Rows& rows) {
    for (const auto& [key, count] : rows) {
        output << key << " - " << count << '\n';
    }
    output << '\n';
}

void WriteJsonObject(std::ostream& output, const Rows& rows) {
    output << '{';
    bool first = true;
    for (const auto& [key, count] : rows) {
        if (!first) {
            output << ", ";
        }
        output << std::quoted(key) << ": " << count;
        first = false;
    }
    output << '}';
}
}

std::string Reporter::GenerateTextReport(const AnalysisResult& data) const {
    std::ostringstream report;
    report << "\033[34mGeneral\033[0m\n\n"
           << "Total requests - " << data.total_processed << '\n'
           << "Successful - " << data.successful_requests << '\n'
           << "Failed - " << data.error_requests << '\n'
           << "Failed Parsing - " << data.failed_parses << '\n'
           << "Filtered out - " << data.filtered_out << '\n'
           << "Source - " << LogSourceToString(data.source) << "\n\n";

    report << "\033[31mLog formats\033[0m\n\n";
    WriteRows(report, Formats(data));

    report << "\033[33mTop IP addresses by errors\033[0m\n\n";
    auto top_ip = SortedByCount(data.ip);
    if (top_ip.size() > 10) {
        top_ip.resize(10);
    }
    WriteRows(report, top_ip);

    report << "\033[32mHTTP errors\033[0m\n\n";
    WriteRows(report, SortedByCount(data.error_counts));

    report << "\033[36mErrors by hour\033[0m\n\n";
    Rows hours(data.time_distribution.begin(), data.time_distribution.end());
    std::sort(hours.begin(), hours.end());
    WriteRows(report, hours);
    return report.str();
}

std::string Reporter::GenerateJsonReport(const AnalysisResult& data) const {
    std::ostringstream report;
    report << "{\n"
           << "  \"total_processed\": " << data.total_processed << ",\n"
           << "  \"successful_requests\": " << data.successful_requests << ",\n"
           << "  \"error_requests\": " << data.error_requests << ",\n"
           << "  \"failed_parses\": " << data.failed_parses << ",\n"
           << "  \"filtered_out\": " << data.filtered_out << ",\n"
           << "  \"source\": " << std::quoted(LogSourceToString(data.source)) << ",\n"
           << "  \"format_counts\": ";
    WriteJsonObject(report, Formats(data));
    report << ",\n  \"ip\": ";
    WriteJsonObject(report, SortedByCount(data.ip));
    report << ",\n  \"error_counts\": ";
    WriteJsonObject(report, SortedByCount(data.error_counts));
    report << ",\n  \"time_distribution\": ";
    Rows hours(data.time_distribution.begin(), data.time_distribution.end());
    std::sort(hours.begin(), hours.end());
    WriteJsonObject(report, hours);
    report << "\n}\n";
    return report.str();
}
