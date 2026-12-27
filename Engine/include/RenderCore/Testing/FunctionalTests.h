#pragma once

#include "RenderCore/Core/Config.h"

#include <string>
#include <vector>

namespace RenderCore {

struct FunctionalTestResult {
    std::string name;
    bool passed = false;
    double durationMs = 0.0;
    std::string errorMessage;
};

// Checks the basic abilities of the selected graphics API on this machine. A failing check
// is reported in the result; it does not stop the remaining checks.
std::vector<FunctionalTestResult> RunFunctionalTests(const Config& config);

} // namespace RenderCore
