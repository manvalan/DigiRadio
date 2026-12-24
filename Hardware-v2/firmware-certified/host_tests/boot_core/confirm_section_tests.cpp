// uses-cert: stamp-file GOLD 8561-2BEB-7675-FC66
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
// uses-cert: stamp GOLD AD07-A938-555F-1DDE
class SetClock final : public core::IMonotonicClock {
public:
    /// Sets the instant the clock reads.
    // uses-cert: stamp GOLD 2C7D-2E16-5D78-3B31
    void set(core::Delay<core::ms> uptime) noexcept { uptime_ = uptime; }

    /// The instant last set.
    // uses-cert: stamp GOLD 7458-66A9-1044-A3BA
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        return at(uptime_);
    }

private:
    core::Delay<core::ms> uptime_{0};
};

/// Fixture: the section over the parts of a board and a clock.
// uses-cert: stamp GOLD B044-AE02-AE8D-E560
class ConfirmSectionTest : public ::testing::Test {
protected:
    /// Runs the hook once at the Ready stage.
    // uses-cert: stamp GOLD 1D83-3D45-7B3B-742E
    void askTheSite()
    {
        board_.progress.publish(boot::ConfirmReadiness::Ready);
        board_.site.hook.askUntilApproved();
    }

    /// The text of the section.
    // uses-cert: stamp GOLD 39A3-EAD4-F835-32F8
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

// uses-cert: stamp GOLD 0A92-73C2-9519-A88D
TEST_F(ConfirmSectionTest, ItsNameIsAccepted)
{
    EXPECT_EQ(section_.name().text(), "confirm");
    const auto list =
        std::to_array<const boot::IHealthSection*>({&section_});
    EXPECT_TRUE(boot::HealthSections::create(list).has_value());
}

// uses-cert: stamp GOLD 011B-3F68-F25C-2C67
TEST_F(ConfirmSectionTest, AtTheStartNothingIsMaturedNorGiven)
{
    EXPECT_EQ(section_.renderValue().value().text(),
              "{\"confirm_window_s\":0,\"confirm_consent\":\"withheld\","
              "\"confirm_consent_from\":\"none\","
              "\"confirm_stable_write\":\"pending\","
              "\"confirm_site\":\"not_asked\","
              "\"confirm_fault\":\"none\","
              "\"confirm_scope\":\"trial\","
              "\"confirm_waiting\":\"listening\"}");
}

// uses-cert: stamp GOLD 5C34-1D43-6AE7-EAD2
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
              "\"confirm_site\":\"not_asked\","
              "\"confirm_fault\":\"none\","
              "\"confirm_scope\":\"trial\","
              "\"confirm_waiting\":\"checks\"}");
}

// uses-cert: stamp GOLD 9BF2-AD99-781A-CC4A
TEST_F(ConfirmSectionTest, ShowsAStableWriteThatFails)
{
    board_.stability.record(boot::StableWrite::Failed);
    EXPECT_NE(section_.renderValue().value().text().find(
                  "\"confirm_stable_write\":\"failed\""),
              std::string_view::npos);
}


// uses-cert: stamp GOLD 2098-6B10-6256-F399
TEST_F(ConfirmSectionTest, ShowsASiteThatApproved)
{
    board_.site.approval.approve();
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_site\":\"approved\""),
              std::string::npos);
}

// uses-cert: stamp GOLD D605-657B-16D8-A7C2
TEST_F(ConfirmSectionTest, ShowsASiteThatWithheld)
{
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_site\":\"withheld\""),
              std::string::npos);
}

// uses-cert: stamp GOLD 9ACA-2B2F-2567-159F
TEST_F(ConfirmSectionTest, ShowsARejectionThatFailed)
{
    board_.progress.publishRejectFailure();
    EXPECT_NE(shown().find("\"confirm_fault\":\"reject_failed\""),
              std::string::npos);
}

/// A missing Required check is told; a failed rejection wins over it.
// uses-cert: stamp GOLD 9ECC-F5E5-1D8A-82CA
TEST_F(ConfirmSectionTest, ShowsAMissingRequiredCheck)
{
    boot::SelfTestReport report{};
    report.record(boot::CheckId::Peripherals, boot::CheckResult::Failed);
    board_.progress.publishChecks(report);
    EXPECT_NE(shown().find("\"confirm_fault\":\"missing_required\""),
              std::string::npos);
    board_.progress.publishRejectFailure();
    EXPECT_NE(shown().find("\"confirm_fault\":\"reject_failed\""),
              std::string::npos);
}

// The provenance of the consent, as the card shows it.
// uses-cert: stamp GOLD 6803-5060-2716-6709
TEST_F(ConfirmSectionTest, ShowsAConsentOfTheSite)
{
    board_.site.approval.approve();
    askTheSite();
    EXPECT_NE(shown().find("\"confirm_consent_from\":\"site\""),
              std::string::npos);
}

// uses-cert: stamp GOLD D3FC-BE2F-5A2F-9F4D
TEST_F(ConfirmSectionTest, ShowsNoSourceOnceTheConsentIsTakenBack)
{
    board_.site.approval.approve();
    askTheSite();
    static_cast<void>(board_.consent.withdraw());
    EXPECT_NE(shown().find("\"confirm_consent_from\":\"none\""),
              std::string::npos);
}

// uses-cert: stamp GOLD C07A-8A81-EB6A-AAF8
TEST_F(ConfirmSectionTest, ShowsTheScopeOfAReleaseConsent)
{
    static_cast<void>(
        board_.consent.grantFromSite(boot::ConsentScope::Release));
    EXPECT_NE(shown().find("\"confirm_scope\":\"release\""),
              std::string::npos);
}
