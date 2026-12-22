// uses-cert: stamp-file GOLD 4088-FBCF-4674-D380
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
// uses-cert: stamp GOLD B44D-F71B-9F91-6A0B
class ConfirmSectionTest : public ::testing::Test {
protected:
    fakes::FakeAnalogView analog_;
    boot::AnalogOnWindow window_;
    fakes::FakeConfirmConsent consent_;
    SetClock clock_;
    boot::ConfirmSection section_{window_, consent_, clock_};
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

// uses-cert: stamp GOLD F7E4-7751-8F99-1D5F
TEST_F(ConfirmSectionTest, AtTheStartNothingIsMaturedNorGiven)
{
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":0,\"confirm_consent\":\"withheld\"}");
}

// uses-cert: stamp GOLD E8CA-73FB-D188-E37B
TEST_F(ConfirmSectionTest, ShowsTheMaturedSecondsAndTheConsent)
{
    analog_.powerOn();
    window_.observe(boot::sampleOf(analog_), at(core::Delay<core::ms>{0}));
    static_cast<void>(consent_.grant());
    clock_.set(boot_test::kOneHourMs);
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":3600,\"confirm_consent\":\"granted\"}");
}
