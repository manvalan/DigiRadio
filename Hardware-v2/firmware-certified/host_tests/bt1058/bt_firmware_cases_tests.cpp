// uses-cert: stamp-file GOLD 222A-49E4-F6C7-7DEA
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
// uses-cert: stamp GOLD A149-D951-E437-A9A7
ModuleModel module(bt1058_test::Firmware firmware,
                   bt1058_test::ModelSettings settings =
                       bt1058_test::rightSettings())
{
    return ModuleModel(std::move(settings), Memory::Keeps,
                       std::move(firmware));
}

// uses-cert: stamp GOLD 2DAD-4A17-3A28-899E
class CaseFixture : public SessionFixture {
protected:
    // uses-cert: stamp GOLD 1061-17B5-7A34-7FFB
    void run(ModuleModel& model)
    {
        converse(model, bt1058_test::kManySteps);
    }
};

/// V2.1.0: the role is MODCFG and the module gets ready.
// uses-cert: stamp GOLD 0AA8-F9DE-4CAF-AEC7
TEST_F(CaseFixture, V210IsReadyWithModcfg)
{
    auto model = module(bt1058_test::v210(), bt1058_test::wrongSettings());
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 1);
    EXPECT_EQ(count("AT+PROFILE\r\n"), 0);
}

/// V2.1.2: the role is PROFILE, without one MODCFG line.
// uses-cert: stamp GOLD 1526-5176-8AB4-AA06
TEST_F(CaseFixture, V212IsReadyWithProfile)
{
    auto model = module(bt1058_test::v212(), {"0", "0", "0"});
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kProfileSet), 1);
    EXPECT_EQ(count(kModeGet), 0);
}

/// A version never seen that takes MODCFG: nothing written when right.
// uses-cert: stamp GOLD 4DB1-01DC-43DE-C37C
TEST_F(CaseFixture, AnUnknownVersionUsesModcfg)
{
    auto model = module(bt1058_test::v900(Roles::Modcfg));
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count("AT+MODCFG=1\r\n"), 0);
    EXPECT_EQ(count(kReboot), 0);
}

/// A version never seen that refuses both is declared unsupported, once.
// uses-cert: stamp GOLD 5391-46AB-29D9-E4B8
TEST_F(CaseFixture, AnUnknownVersionWithoutARoleIsDeclared)
{
    auto model = module(bt1058_test::v900(Roles::Neither));
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(kModeGet), 1);
    EXPECT_EQ(count(kReboot), 0);
}

/// Without a role the module still does not stay visible.
// uses-cert: stamp GOLD 713A-8A92-1EA1-AD39
TEST_F(CaseFixture, WithoutARoleThePairingWindowIsStillClosed)
{
    auto model = module(bt1058_test::v900(Roles::Neither), {"0", "0", "0"});
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(bt1058_test::kPairOff), 1);
}

/// A module that does not answer AT+VER is an unknown one.
// uses-cert: stamp GOLD F2F6-006D-9480-D1CC
TEST_F(CaseFixture, ASilentVersionQueryIsAnUnknownFirmware)
{
    tickAt(kStartMs);
    write();
    tickAt(kStartMs + bt1058::kBtCommandTimeoutMs);
    EXPECT_EQ(status(), BtStatus::Configuring);
    EXPECT_EQ(write(), kModeGet);
}

}  // namespace
