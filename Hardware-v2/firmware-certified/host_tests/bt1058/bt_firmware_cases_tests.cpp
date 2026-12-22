// uses-cert: stamp-file GOLD 54A3-8300-C62C-0BB0
/// @file
/// The session with a module of each firmware, and with a mute one.
#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "bt1058/bt_channel_constants.hpp"
#include "bt_session_rig.hpp"

namespace {

using boot::BtStatus;
using bt1058_test::kModeGet;
using bt1058_test::kReboot;
using bt1058_test::kStartMs;
using bt1058_test::Memory;
using bt1058_test::ModuleModel;
using bt1058_test::Roles;
using bt1058_test::SessionFixture;

constexpr std::string_view kProfileSet = bt1058::kAtProfileSetSource;

/// A module with these settings and this firmware.
// uses-cert: stamp GOLD A282-DA8B-9349-2A88
ModuleModel module(bt1058_test::Firmware firmware,
                   bt1058_test::ModelSettings settings =
                       bt1058_test::rightSettings())
{
    return ModuleModel(std::move(settings), Memory::Keeps,
                       std::move(firmware));
}

// uses-cert: stamp GOLD 9D9F-F1F1-23C0-C903
class CaseFixture : public SessionFixture {
protected:
    // uses-cert: stamp GOLD 5ED4-E4CC-6BDD-F376
    void run(ModuleModel& model)
    {
        converse(model, bt1058_test::kManySteps);
    }
};

/// V2.1.0: the role is MODCFG and the module gets ready.
// uses-cert: stamp GOLD 0D16-8F08-5A37-8F72
TEST_F(CaseFixture, V210IsReadyWithModcfg)
{
    auto model = module(bt1058_test::v210(), bt1058_test::wrongSettings());
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 1);
    EXPECT_EQ(count("AT+PROFILE\r\n"), 0);
}

/// V2.1.2: the role is PROFILE, without one MODCFG line.
// uses-cert: stamp GOLD C20D-2A05-3A8A-70A2
TEST_F(CaseFixture, V212IsReadyWithProfile)
{
    auto model = module(bt1058_test::v212(), {"0", "0", "0"});
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kProfileSet), 1);
    EXPECT_EQ(count(kModeGet), 0);
}

/// A version never seen that takes MODCFG: nothing written when right.
// uses-cert: stamp GOLD 03C6-094D-E360-4D78
TEST_F(CaseFixture, AnUnknownVersionUsesModcfg)
{
    auto model = module(bt1058_test::v900(Roles::Modcfg));
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 0);
    EXPECT_EQ(count(kReboot), 0);
}

/// A version never seen that refuses both is declared unsupported, once.
// uses-cert: stamp GOLD BEC4-E32A-6CCF-DD9B
TEST_F(CaseFixture, AnUnknownVersionWithoutARoleIsDeclared)
{
    auto model = module(bt1058_test::v900(Roles::Neither));
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(kModeGet), 1);
    EXPECT_EQ(count(kReboot), 0);
}

/// Without a role the module still does not stay visible.
// uses-cert: stamp GOLD E6F1-E3F9-48F9-EBE3
TEST_F(CaseFixture, WithoutARoleThePairingWindowIsStillClosed)
{
    auto model = module(bt1058_test::v900(Roles::Neither), {"0", "0", "0"});
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(bt1058_test::kPairOff), 1);
}

/// A module that does not answer AT+VER is an unknown one.
// uses-cert: stamp GOLD 87FD-FE0C-2664-A8C0
TEST_F(CaseFixture, ASilentVersionQueryIsAnUnknownFirmware)
{
    tickAt(kStartMs);
    write();
    tickAt(kStartMs + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
    EXPECT_EQ(write(), kModeGet);
}

}  // namespace
