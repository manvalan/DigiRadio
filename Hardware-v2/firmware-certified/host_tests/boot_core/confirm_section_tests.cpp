// uses-cert: stamp-file GOLD 8986-4366-5C08-7D8D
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
// uses-cert: stamp GOLD 751D-EA6A-0C0B-7C6B
class ConfirmSectionTest : public ::testing::Test {
protected:
    /// Runs the hook once at the Ready stage.
    // uses-cert: stamp GOLD 8CF7-FB7B-28ED-A698
    void askTheSite()
    {
        board_.progress.publish(boot::ConfirmReadiness::Ready);
        board_.site.hook.askUntilApproved();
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
                              board_.stability, board_.site.hook},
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

// uses-cert: stamp GOLD B444-247E-5975-1792
TEST_F(ConfirmSectionTest, AtTheStartNothingIsMaturedNorGiven)
{
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":0,\"confirm_consent\":\"withheld\","
              "\"confirm_consent_from\":\"none\","
              "\"confirm_stable_write\":\"pending\","
              "\"confirm_site\":\"not_asked\"}");
}

// uses-cert: stamp GOLD E2B7-A6E6-3D7A-BCFC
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
              "\"confirm_consent_from\":\"local\","
              "\"confirm_stable_write\":\"recorded\","
              "\"confirm_site\":\"not_asked\"}");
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

// The provenance of the consent, as the card shows it.
// uses-cert: stamp GOLD FA3A-1A1F-9891-DA11
TEST_F(ConfirmSectionTest, ShowsAConsentOfTheSite)
{
    board_.site.approval.approve();
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_consent_from\":\"site\""),
              std::string::npos);
}

// uses-cert: stamp GOLD 55B9-8805-71A4-9BEA
TEST_F(ConfirmSectionTest, ShowsNoSourceOnceTheConsentIsTakenBack)
{
    board_.site.approval.approve();
    askTheSite();
    static_cast<void>(board_.consent.withdraw());
    EXPECT_NE(shown().find("\"confirm_consent_from\":\"none\""),
              std::string::npos);
}
