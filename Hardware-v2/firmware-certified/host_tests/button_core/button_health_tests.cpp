// uses-cert: stamp-file GOLD 1C2D-ED7A-FF35-0A74
/// @file
/// Host tests of the "button" member of the health card.

#include <gtest/gtest.h>

#include <string>

#include "button/button_health.hpp"
#include "button_test_constants.hpp"

using button::ToggleOutcome;

namespace {

/// A report the test sets.
// uses-cert: stamp GOLD 94F1-C4B3-84B1-B1C7
class SetReport final : public button::IButtonReport {
public:
    /// The outcome set.
    // uses-cert: stamp GOLD E603-E0BB-B1AA-7D5B
    [[nodiscard]] ToggleOutcome lastOutcome() const noexcept override
    {
        return last;
    }

    /// The count set.
    // uses-cert: stamp GOLD 60DF-8220-1379-61E8
    [[nodiscard]] std::uint32_t overflows() const noexcept override
    {
        return lost;
    }

    /// Whether it is armed, as set.
    // uses-cert: stamp GOLD CBE5-A6F8-D589-7AE4
    [[nodiscard]] bool armed() const noexcept override { return live; }

    /// What the last touch did.
    ToggleOutcome last{ToggleOutcome::None};
    /// Whether touches are read.
    bool live{false};
    /// Times edges were lost.
    std::uint32_t lost{0};
};

}  // namespace

// uses-cert: stamp GOLD C18A-D6E2-C048-A9CC
TEST(ButtonHealth, IsNamedButtonAndSaysNothingUntilBound)
{
    const button::ButtonHealth health;

    EXPECT_EQ(health.name().text(), "button");
    EXPECT_FALSE(health.renderValue().has_value());
}

// uses-cert: stamp GOLD 51D6-6B32-B2B9-90FD
TEST(ButtonHealth, SaysTheLastTouchAndTheLostEdges)
{
    button::ButtonHealth health;
    SetReport report;
    health.bind(report);
    ASSERT_TRUE(health.renderValue().has_value());
    EXPECT_EQ(health.renderValue()->text(),
              R"({"armed":false,"last":"none","overflows":0})");

    report.last = ToggleOutcome::RefusedRestart;
    report.lost = 1;
    report.live = true;

    EXPECT_EQ(health.renderValue()->text(),
              R"({"armed":true,"last":"restart_pending","overflows":1})");
}
