// uses-cert: stamp-file GOLD 69A3-E89F-B514-E052
/// @file
/// Host tests of the translation of the held sounds.

#include <gtest/gtest.h>

#include <optional>
#include <utility>

#include "dsp_error_outcomes.hpp"
#include "dsp_ports/held_errors.hpp"

/// Each held cause gives its Held error and every other cause gives none.
// uses-cert: stamp GOLD 9FF0-87BD-46F5-246C
TEST(HeldErrors, NamesOnlyTheHeldCausesWithTheirReason)
{
    for (const auto& row : dsp_ports::test::outcomes::kCauses) {
        const auto held = svc::isHeld(row.route)
            ? std::optional{row.route}
            : std::nullopt;
        EXPECT_EQ(dsp_ports::heldSourceErrorOf(row.cause), held)
            << "cause " << static_cast<int>(std::to_underlying(row.cause));
    }
}
