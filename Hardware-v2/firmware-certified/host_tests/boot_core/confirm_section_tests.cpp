// uses-cert: stamp-file GOLD 1D33-445F-1D35-7CFF
/// @file
/// Host tests of the "confirm" member of the health card.

#include <gtest/gtest.h>

#include "boot/confirm_section.hpp"
#include "boot/health_sections.hpp"
#include "fakes_io.hpp"
#include "test_constants.hpp"
#include "../instant_at.hpp"

namespace {

using test_time::at;

/// Clock that reads what the test sets.
// uses-cert: stamp GOLD 9592-BB33-DAE2-E1C7
class SetClock final : public core::IMonotonicClock {
public:
    /// Sets the instant the clock reads.
    // uses-cert: stamp GOLD 2B00-FC07-E650-ED41
    void set(core::Delay<core::ms> uptime) noexcept { uptime_ = uptime; }

    /// The instant last set.
    // uses-cert: stamp GOLD 5EE3-7AFF-1319-0515
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at(uptime_);
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Fixture: the section over a window, a consent and a clock.
// uses-cert: stamp GOLD FCE6-1EA9-D6F3-37F7
class ConfirmSectionTest : public ::testing::Test {
protected:
    fakes::FakeAnalogView analog_;
    boot::AnalogOnWindow window_;
    fakes::FakeConfirmConsent consent_;
    SetClock clock_;
    boot::StabilityRecord stability_;
    boot::ConfirmSection section_{window_, consent_, clock_, stability_};
};

}  // namespace

// uses-cert: stamp GOLD F3F2-3FC3-B314-EB4C
TEST_F(ConfirmSectionTest, ItsNameIsAccepted)
{
    EXPECT_EQ(section_.name().text(), "confirm");
    const auto list =
        std::to_array<const boot::IHealthSection*>({&section_});
    EXPECT_TRUE(boot::HealthSections::create(list).has_value());
}

// uses-cert: stamp GOLD 4D1F-424A-7550-20EC
TEST_F(ConfirmSectionTest, AtTheStartNothingIsMaturedNorGiven)
{
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":0,\"confirm_consent\":\"withheld\","
              "\"confirm_stable_write\":\"pending\"}");
}

// uses-cert: stamp GOLD D581-DA5F-0406-4BA7
TEST_F(ConfirmSectionTest, ShowsTheMaturedSecondsAndTheConsent)
{
    analog_.powerOn();
    window_.observe(boot::sampleOf(analog_), at(core::Delay<core::ms>{0}));
    static_cast<void>(consent_.grant());
    clock_.set(boot_test::kOneHourMs);
    stability_.record(boot::StableWrite::Recorded);
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":3600,\"confirm_consent\":\"granted\","
              "\"confirm_stable_write\":\"recorded\"}");
}

// uses-cert: stamp GOLD 01CD-1538-0D5C-5A5A
TEST_F(ConfirmSectionTest, ShowsAStableWriteThatFails)
{
    stability_.record(boot::StableWrite::Failed);
    EXPECT_NE(section_.renderValue().value().text().find(
                  "\"confirm_stable_write\":\"failed\""),
              std::string_view::npos);
}

