// uses-cert: stamp-file GOLD 8557-DC2F-044E-FCAF
/// @file
/// Tests of the switch to the safe image: every path that makes one notes
/// its reason before the restart.

#include <array>
#include <string_view>
#include <utility>

#include <gtest/gtest.h>

#include "application_fixtures.hpp"
#include "boot/recovery_endpoint.hpp"
#include "boot/safe_switch.hpp"
#include "test_constants.hpp"

namespace {

using boot::SafeSwitchReason;
using test_time::at;

/// A board on trial whose note starts empty.
// uses-cert: stamp GOLD DD51-B84F-1C96-57E1
class SafeSwitchTest : public ApplicationTest {
protected:
    /// Runs the start order once.
    // uses-cert: stamp GOLD E0B4-F378-17FD-1812
    void start()
    {
        static_cast<void>(app_.startOrder());
    }

    /// The reason that was noted, after exactly one switch.
    // uses-cert: stamp GOLD C9B3-A0AA-0914-C8F8
    void expectOneSwitchFor(SafeSwitchReason reason)
    {
        EXPECT_EQ(log_.countOf("control.restart"), 1U);
        EXPECT_EQ(recovery_.safeWay.note.held, reason);
    }

    boot::Application app_{services()};
};

/// A board held at the BOOT button from the start.
// uses-cert: stamp GOLD C45F-D3F6-7DA7-EFC1
class HeldButtonTest : public ApplicationTest {
protected:
    // uses-cert: stamp GOLD DEA6-8453-4F9B-BD7D
    HeldButtonTest() : ApplicationTest(boot::ButtonLevel::Pressed) {}
};

}  // namespace

// uses-cert: stamp GOLD FA43-7EFB-82AD-D937
TEST_F(SafeSwitchTest, NoWayInOnTrialIsNoted)
{
    network_.waysIn.held = boot::WaysIn::None;
    start();

    static_cast<void>(app_.confirmTick(at(boot::kNoAccessPathSafeDelay)));

    expectOneSwitchFor(SafeSwitchReason::NoAccessPath);
}

// uses-cert: stamp GOLD 30F0-A922-E433-5AB9
TEST_F(SafeSwitchTest, AbnormalResetsAreNoted)
{
    guarding_.history.setAbnormalCount(boot::kMaxAbnormalResets);

    start();

    expectOneSwitchFor(SafeSwitchReason::AbnormalResets);
}

// uses-cert: stamp GOLD C3DA-FD85-2724-E8BA
TEST_F(SafeSwitchTest, AnUnreadableGuardIsNoted)
{
    guarding_.history.failReads();

    start();

    expectOneSwitchFor(SafeSwitchReason::GuardUnreadable);
}

// uses-cert: stamp GOLD 560A-13CA-AA93-E1A3
TEST_F(SafeSwitchTest, AStackThatDoesNotStartIsNoted)
{
    network_.stack.failStart();

    start();

    expectOneSwitchFor(SafeSwitchReason::NetworkStack);
}

// uses-cert: stamp GOLD AA9D-EFAB-665D-A26B
TEST_F(HeldButtonTest, TheButtonIsNoted)
{
    auto app = application();

    static_cast<void>(app.startOrder());

    EXPECT_EQ(recovery_.safeWay.note.held, SafeSwitchReason::BootButton);
}

// uses-cert: stamp GOLD F987-ECA9-D747-78BB
TEST_F(SafeSwitchTest, ARequestOverTheRouteIsNoted)
{
    const boot::InstallStatusCell install;
    boot::RecoveryEndpoint endpoint{
        recovery_.slots, recovery_.control, install,
        recovery_.safeWay.way()};

    static_cast<void>(endpoint.handle(
        {boot::HttpMethod::Post, boot::kRecoveryPath, {}}));

    expectOneSwitchFor(SafeSwitchReason::Requested);
}

/// No way into a slot that is being rewritten, and nothing is noted of it.
// uses-cert: stamp GOLD DEFF-BE08-40DD-72A3
TEST_F(SafeSwitchTest, ASlotTakenForRewriteIsNotNoted)
{
    ASSERT_TRUE(
        recovery_.safeWay.arbiter.claim(boot::SafeSlotUse::Rewrite));
    network_.stack.failStart();

    start();

    EXPECT_EQ(recovery_.safeWay.note.held, std::nullopt);
}

/// The note is written after the slot is selected and before the restart.
// uses-cert: stamp GOLD 6977-F628-62F8-79FC
TEST_F(SafeSwitchTest, TheNoteComesBeforeTheRestart)
{
    network_.stack.failStart();

    start();

    const auto& calls = log_.calls();
    const auto restart = std::ranges::find(calls, "control.restart");
    const auto note = std::ranges::find(calls, "note.record.4");
    EXPECT_LT(note, restart);
    EXPECT_NE(restart, calls.end());
}

// uses-cert: stamp GOLD 419D-0A90-00AE-BFC5
TEST_F(SafeSwitchTest, AFailedNoteDoesNotStopTheSwitch)
{
    recovery_.safeWay.note.broken = true;
    network_.stack.failStart();

    start();

    EXPECT_EQ(log_.countOf("note.record.4"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

// uses-cert: stamp GOLD AE1E-D764-5FDF-F5CB
TEST_F(SafeSwitchTest, NothingIsNotedWithoutASafeImage)
{
    recovery_.slots.setRunning(kSecondSlot);
    network_.stack.failStart();

    start();

    EXPECT_EQ(recovery_.safeWay.note.held, std::nullopt);
}

// uses-cert: stamp GOLD 3F2B-FB53-CDE4-470D
TEST(SafeSwitchReasonTest, EveryReasonHasItsName)
{
    const std::array<std::pair<SafeSwitchReason, std::string_view>, 2> ends{
        {{SafeSwitchReason::NoAccessPath, "no_access_path"},
         {SafeSwitchReason::GuardUnreadable, "guard_unreadable"}}};
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::Rejected),
              "rejected");
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::Rollback),
              "rollback");
    for (const auto& [reason, name] : ends) {
        EXPECT_EQ(boot::safeSwitchReasonName(reason), name);
    }
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::BootButton),
              "boot_button");
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::AbnormalResets),
              "abnormal_resets");
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::Requested),
              "requested");
    EXPECT_EQ(boot::safeSwitchReasonName(SafeSwitchReason::NetworkStack),
              "network_stack");
}
