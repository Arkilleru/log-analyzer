#pragma once

#include "common.h"

#include <string_view>

class Parser {
public:
    LogInformation Parse(std::string_view line) const;
};
