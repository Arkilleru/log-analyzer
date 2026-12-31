#pragma once

#include "common.h"

class Statistics {
public:
    void Process(const LogInformation& data, AnalysisResult& res);
    std::string ExtractHour(const std::string& time);
};
