#pragma once

#include "../core/common.h"

class Reporter {
public:
    std::string GenerateTextReport(const AnalysisResult& data) const;
    std::string GenerateJsonReport(const AnalysisResult& data) const;
};
