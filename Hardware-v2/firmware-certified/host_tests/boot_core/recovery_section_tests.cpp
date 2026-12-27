// uses-cert: stamp-file GOLD FEF6-F1B5-5CF7-FB5C
/// @file
/// Host tests of the "recovery" section of the health card.

#include <array>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/health_sections.hpp"
#include "boot/recovery_section.hpp"
#include "boot/safe_return_status.hpp"
#include "brownout_fakes.hpp"
#include "fake_restart_pending.hpp"
#include "fake_safe_switch_note.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "health_sections_test_constants.hpp"

namespace {

/// A count that no boot has recorded.
const boot::BrownoutTally kNothingCounted;

/// No restart is pending.
const fakes::FakeRestartPending kNoRestart;

/// A board on which no switch to the safe image was ever noted.
// uses-cert: stamp GOLD 5A46-6F72-7017-5A87
class NoSwitchNoted final : public boot::ISafeSwitchNote {
public:
    /// Nothing noted.
    [[nodiscard]] std::expected<std::optional<boot::SafeSwitchReason>,
                                boot::HistoryError>
    // uses-cert: stamp GOLD 4D7D-107B-E6BD-97BA
    read() const noexcept override
    {
        return std::nullopt;
    }

    /// Never asked by the section; it writes nothing.
    // uses-cert: stamp GOLD 4E95-3257-ED6E-B2AA
    [[nodiscard]] std::expected<void, boot::HistoryError> record(
        boot::SafeSwitchReason) noexcept override
    {
        return {};
    }
};

/// The note of the tests that do not look at it.
const NoSwitchNoted kNoSwitch;

}  // namespace

/// The section has the fixed name of its member.
// uses-cert: stamp GOLD F38D-B8AC-4029-490F
TEST(RecoverySectionTest, IsNamedRecovery)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    EXPECT_EQ(section.name().text(), "recovery");
}

/// With no failed request the return to the safe image is ok.
// uses-cert: stamp GOLD 3B15-862C-B44B-C8AD
TEST(RecoverySectionTest, ReportsOkWhenNothingFailed)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\","
              "\"brownout_count\":null,\"restart_pending\":false,"
              "\"last_switch\":\"none\"}");
}

/// A failure published after the composition is read at the next call.
// uses-cert: stamp GOLD E34A-5CD4-DD62-A7A9
TEST(RecoverySectionTest, ReportsAFailedReturn)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    cell.set(boot::SafeReturnStatus::Failed);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"failed\","
              "\"brownout_count\":null,\"restart_pending\":false,"
              "\"last_switch\":\"none\"}");
}

/// The minimal mode is told apart from a failed return.
// uses-cert: stamp GOLD 346B-1CE0-C63F-5357
TEST(RecoverySectionTest, ReportsTheMinimalMode)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    cell.set(boot::SafeReturnStatus::MinimalMode);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"minimal_mode\","
              "\"brownout_count\":null,\"restart_pending\":false,"
              "\"last_switch\":\"none\"}");
}

/// A board that stays for want of a safe image says so.
// uses-cert: stamp GOLD EEDD-2853-BB25-7282
TEST(RecoverySectionTest, ReportsTheMissingSafeImage)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    cell.set(boot::SafeReturnStatus::SafeMissing);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"safe_missing\","
              "\"brownout_count\":null,\"restart_pending\":false,"
              "\"last_switch\":\"none\"}");
}

/// Only the missing safe image goes away when the stack is up.
// uses-cert: stamp GOLD 01A6-0442-304C-4BEA
TEST(RecoverySectionTest, ClearingKeepsEveryOtherStatus)
{
    boot::SafeReturnStatusCell cell;
    cell.set(boot::SafeReturnStatus::SafeMissing);
    cell.clearSafeMissing();
    EXPECT_EQ(cell.get(), boot::SafeReturnStatus::NotFailed);
    cell.set(boot::SafeReturnStatus::Failed);
    cell.clearSafeMissing();
    EXPECT_EQ(cell.get(), boot::SafeReturnStatus::Failed);
    cell.set(boot::SafeReturnStatus::MinimalMode);
    cell.clearSafeMissing();
    EXPECT_EQ(cell.get(), boot::SafeReturnStatus::MinimalMode);
}

/// The brownouts counted at this boot are read only in the section.
// uses-cert: stamp GOLD A55E-BDFF-8BD5-05C2
TEST(RecoverySectionTest, ReportsTheBrownoutCount)
{
    const boot::SafeReturnStatusCell cell;
    fakes::CallLog calls;
    fakes::FakeResetHistory resets{calls};
    resets.setLastReset(boot::ResetKind::Brownout);
    fakes::FakeBrownoutLog log;
    boot::BrownoutTally tally;
    tally.recordBoot(resets, log);
    const boot::RecoverySection section{cell, tally, kNoRestart,
                                        kNoSwitch};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\",\"brownout_count\":1,"
              "\"restart_pending\":false,"
              "\"last_switch\":\"none\"}");
}

/// The whole answer of the health route carries the section, and the card
/// accepts its name.
// uses-cert: stamp GOLD F9AE-7A37-02D1-A85C
TEST(RecoverySectionTest, HealthAnswerContainsTheSection)
{
    boot::SafeReturnStatusCell cell;
    cell.set(boot::SafeReturnStatus::Failed);
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart, kNoSwitch};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    boot::HealthEndpoint endpoint{
        health, boot::BuildInfo{boot_test::kSectionsFirmware}, *sections};
    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_NE(response.body.find(
                  ",\"recovery\":{\"safe_return\":\"failed\","
                  "\"brownout_count\":null,"
                  "\"restart_pending\":false,"
                  "\"last_switch\":\"none\"}}"),
              std::string::npos)
        << response.body;
    EXPECT_TRUE(api::JsonReader::parse(response.body).has_value());
}

/// Before the installer has moved: idle, nothing stopped, slot not read.
// uses-cert: stamp GOLD 9EAE-3251-38F6-9017
TEST(RecoverySectionTest, ReportsTheInstallationNotStarted)
{
    const boot::SafeReturnStatusCell cell;
    const boot::InstallStatusCell install;
    const boot::RecoverySection section{cell, kNothingCounted, kNoRestart,
                                        {kNoSwitch, install}};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\",\"brownout_count\":null,"
              "\"restart_pending\":false,\"last_switch\":\"none\","
              "\"stage\":\"idle\",\"last\":null,\"slot\":\"unknown\"}");
}

/// The words the card writes for the stages.
// uses-cert: stamp GOLD DC8F-025E-6F43-4438
TEST(InstallStatusNames, NamesEveryStage)
{
    using boot::InstallStage;
    const std::pair<InstallStage, std::string_view> wanted[] = {
        {InstallStage::Idle, "idle"}, {InstallStage::Fetching, "fetching"},
        {InstallStage::Verified, "verified"},
        {InstallStage::Erasing, "erasing"},
        {InstallStage::Writing, "writing"},
        {InstallStage::Sealing, "sealing"},
        {InstallStage::Checking, "checking"},
        {InstallStage::Recording, "recording"},
        {InstallStage::Done, "done"}, {InstallStage::Failed, "failed"},
        {InstallStage::Restoring, "restoring"},
        {InstallStage::Retrying, "retrying"}};
    for (const auto& [stage, name] : wanted) {
        EXPECT_EQ(boot::nameOf(stage), name);
    }
}

/// The words the card writes for what the slot holds.
// uses-cert: stamp GOLD 5DAC-D33B-6C4D-5068
TEST(InstallStatusNames, NamesEverySlot)
{
    using boot::CardSlot;
    EXPECT_EQ(boot::nameOf(CardSlot::Unknown), "unknown");
    EXPECT_EQ(boot::nameOf(CardSlot::Empty), "empty");
    EXPECT_EQ(boot::nameOf(CardSlot::Production), "production");
    EXPECT_EQ(boot::nameOf(CardSlot::Safe), "safe");
}

/// A restart asked after the composition shows at the next call.
// uses-cert: stamp GOLD 0BA6-0C01-67B7-D9AA
TEST(RecoverySectionTest, ReportsAPendingRestart)
{
    const boot::SafeReturnStatusCell cell;
    fakes::FakeRestartPending restart;
    const boot::RecoverySection section{cell, kNothingCounted, restart,
                                        kNoSwitch};
    restart.value = core::RestartPending::Yes;
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\",\"brownout_count\":null,"
              "\"restart_pending\":true,"
              "\"last_switch\":\"none\"}");
}

/// The note is read at each call: its reason by name, or unknown when it
/// cannot be read.
// uses-cert: stamp GOLD 49BC-EAF8-B213-CB1A
TEST(RecoverySectionTest, ReportsTheLastSwitch)
{
    const boot::SafeReturnStatusCell cell;
    fakes::CallLog calls;
    fakes::FakeSafeSwitchNote note{calls};
    const boot::RecoverySection section{cell, kNothingCounted, kNoRestart,
                                        note};
    note.held = boot::SafeSwitchReason::NoAccessPath;
    EXPECT_NE(section.renderValue().value().text().find(
                  "\"last_switch\":\"no_access_path\""),
              std::string::npos);
    note.broken = true;
    EXPECT_NE(section.renderValue().value().text().find(
                  "\"last_switch\":\"unknown\""),
              std::string::npos);
}
