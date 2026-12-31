#include "statistics.h"

std::string Statistics::ExtractHour(const std::string& time) {
    const auto colon = time.find(':');
    if (colon == std::string::npos || time.size() - colon < 3) {
        return {};
    }
    return time.substr(colon + 1, 2);
}

void Statistics::Process(const LogInformation& data, AnalysisResult& res) {
    if (!data.parse_success) {
        ++res.failed_parses;
        return;
    }

    ++res.total_processed;
    ++res.format_counts[data.format];
    if (data.status < 400) {
        ++res.successful_requests;
    } else {
        ++res.error_requests;
        ++res.ip[data.ip];
        ++res.error_counts[std::to_string(data.status)];
        const auto hour = ExtractHour(data.time);
        if (!hour.empty()) {
            ++res.time_distribution[hour + ":00"];
        }
    }
}
