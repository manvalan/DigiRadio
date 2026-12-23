// uses-cert: stamp-file GOLD 68E4-63C9-B5AD-C40D
/// @file
/// Host tests of the "confirm" member of the health card.

#include <string>

#include <gtest/gtest.h>

#include "boot/confirm_section.hpp"
#include "boot/health_sections.hpp"
#include "fake_confirmation.hpp"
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

/// Fixture: the section over the parts of a board and a clock.
// uses-cert: stamp GOLD 5BEA-B78C-680A-04F7
class ConfirmSectionTest : public ::testing::Test {
protected:
    /// Runs the hook once at the Ready stage.
    // uses-cert: stamp GOLD 8DAD-6B8D-7D11-19BC
    void askTheSite()
    {
        board_.progress.publish(boot::ConfirmReadiness::Ready);
        board_.site.hook.askOnceWhenReady();
    }

    /// The text of the section.
    // uses-cert: stamp GOLD D9F6-AA14-E025-3D7D
    [[nodiscard]] std::string shown() const
    {
        return std::string{section_.renderValue().value().text()};
    }

    fakes::FakeConfirmation board_;
    SetClock clock_;
    boot::ConfirmSection section_{
        boot::ConfirmReadings{board_.window, board_.consent,
                              board_.stability, board_.site.hook,
                              board_.progress},
        clock_};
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

// uses-cert: stamp GOLD BF91-58CE-B1F3-957A
TEST_F(ConfirmSectionTest, AtTheStartNothingIsMaturedNorGiven)
{
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":0,\"confirm_consent\":\"withheld\","
              "\"confirm_stable_write\":\"pending\","
              "\"confirm_site\":\"not_asked\","
              "\"confirm_reject\":\"none\"}");
}

// uses-cert: stamp GOLD 8D81-1170-1792-19B7
TEST_F(ConfirmSectionTest, ShowsTheMaturedSecondsAndTheConsent)
{
    board_.analog.powerOn();
    board_.window.observe(boot::sampleOf(board_.analog),
                          at(core::Delay<core::ms>{0}));
    static_cast<void>(board_.consent.grant());
    clock_.set(boot_test::kOneHourMs);
    board_.stability.record(boot::StableWrite::Recorded);
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":3600,\"confirm_consent\":\"granted\","
              "\"confirm_stable_write\":\"recorded\","
              "\"confirm_site\":\"not_asked\","
              "\"confirm_reject\":\"none\"}");
}

// uses-cert: stamp GOLD E6B3-3938-682D-17D5
TEST_F(ConfirmSectionTest, ShowsAStableWriteThatFails)
{
    board_.stability.record(boot::StableWrite::Failed);
    EXPECT_NE(section_.renderValue().value().text().find(
                  "\"confirm_stable_write\":\"failed\""),
              std::string_view::npos);
}


// uses-cert: stamp GOLD 29FE-1CA7-3F70-AD05
TEST_F(ConfirmSectionTest, ShowsASiteThatApproved)
{
    board_.site.approval.approve();
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_site\":\"approved\""),
              std::string::npos);
}

// uses-cert: stamp GOLD 1B3B-BBD5-83A4-11AC
TEST_F(ConfirmSectionTest, ShowsASiteThatWithheld)
{
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_site\":\"withheld\""),
              std::string::npos);
}

// uses-cert: stamp GOLD 0075-B4C3-69D4-C432
TEST_F(ConfirmSectionTest, ShowsARejectionThatFailed)
{
    board_.progress.publishRejectFailure();
    EXPECT_NE(shown().find("\"confirm_reject\":\"reject_failed\""),
              std::string::npos);
}
