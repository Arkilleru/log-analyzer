#pragma once

#include "common.h"

class Analyzer {
public:
    AnalysisResult analyze(const std::string& path, const AnalysisOptions& options = {}) const;
};
