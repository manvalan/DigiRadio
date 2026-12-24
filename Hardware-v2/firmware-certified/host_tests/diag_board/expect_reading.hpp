// uses-cert: stamp-file GOLD 5AE4-F8DC-D54C-2A66
/// @file
/// Assertion on the reading of a check.
#pragma once

#include <string_view>

#include <gtest/gtest.h>

#include "diag/diag_check.hpp"

namespace diag_test {

/// Expects the outcome and the detail of the reading of the check.
// uses-cert: stamp GOLD AB37-5BDC-B440-B5E7
inline void expectReading(const diag::IDiagCheck& check,
                          diag::Outcome outcome, std::string_view detail)
{
    const auto reading = check.read();
    EXPECT_EQ(reading.outcome, outcome);
    EXPECT_EQ(std::string_view{reading.detail.data()}, detail);
}

}  // namespace diag_test
