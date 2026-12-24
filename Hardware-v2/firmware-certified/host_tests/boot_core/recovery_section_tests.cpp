// uses-cert: stamp-file GOLD A56F-8BB6-F366-611C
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
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "health_sections_test_constants.hpp"

namespace {

/// A count that no boot has recorded.
const boot::BrownoutTally kNothingCounted;

/// No restart is pending.
const fakes::FakeRestartPending kNoRestart;

}  // namespace

/// The section has the fixed name of its member.
// uses-cert: stamp GOLD 6946-D790-2E3A-7E85
TEST(RecoverySectionTest, IsNamedRecovery)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart};
    EXPECT_EQ(section.name().text(), "recovery");
}

/// With no failed request the return to the safe image is ok.
// uses-cert: stamp GOLD 5EC8-6A94-E8EA-3E8D
TEST(RecoverySectionTest, ReportsOkWhenNothingFailed)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\","
              "\"brownout_count\":null,\"restart_pending\":false}");
}

/// A failure published after the composition is read at the next call.
// uses-cert: stamp GOLD 1F8C-7DBC-4A98-8E59
TEST(RecoverySectionTest, ReportsAFailedReturn)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart};
    cell.set(boot::SafeReturnStatus::Failed);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"failed\","
              "\"brownout_count\":null,\"restart_pending\":false}");
}

/// The minimal mode is told apart from a failed return.
// uses-cert: stamp GOLD 3194-422E-A3D6-9386
TEST(RecoverySectionTest, ReportsTheMinimalMode)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart};
    cell.set(boot::SafeReturnStatus::MinimalMode);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"minimal_mode\","
              "\"brownout_count\":null,\"restart_pending\":false}");
}

/// The brownouts counted at this boot are read only in the section.
// uses-cert: stamp GOLD E539-1279-5E11-532A
TEST(RecoverySectionTest, ReportsTheBrownoutCount)
{
    const boot::SafeReturnStatusCell cell;
    fakes::CallLog calls;
    fakes::FakeResetHistory resets{calls};
    resets.setLastReset(boot::ResetKind::Brownout);
    fakes::FakeBrownoutLog log;
    boot::BrownoutTally tally;
    tally.recordBoot(resets, log);
    const boot::RecoverySection section{cell, tally, kNoRestart};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\",\"brownout_count\":1,"
              "\"restart_pending\":false}");
}

/// The whole answer of the health route carries the section, and the card
/// accepts its name.
// uses-cert: stamp GOLD 320F-1A8F-A1DA-2C31
TEST(RecoverySectionTest, HealthAnswerContainsTheSection)
{
    boot::SafeReturnStatusCell cell;
    cell.set(boot::SafeReturnStatus::Failed);
    const boot::RecoverySection section{cell, kNothingCounted,
                                        kNoRestart};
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
                  "\"restart_pending\":false}}"),
              std::string::npos)
        << response.body;
    EXPECT_TRUE(api::JsonReader::parse(response.body).has_value());
}

/// A restart asked after the composition shows at the next call.
// uses-cert: stamp GOLD 70B1-6628-A3EC-5083
TEST(RecoverySectionTest, ReportsAPendingRestart)
{
    const boot::SafeReturnStatusCell cell;
    fakes::FakeRestartPending restart;
    const boot::RecoverySection section{cell, kNothingCounted, restart};
    restart.value = boot::RestartPending::Yes;
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\",\"brownout_count\":null,"
              "\"restart_pending\":true}");
}
