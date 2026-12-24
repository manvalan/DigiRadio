// uses-cert: stamp-file GOLD 95E3-D652-EC49-6587
/// @file
/// PROFILE is read first, saved before it is written and written once: one
/// test for each branch, on the service and on the NVS adapter.
#include <gtest/gtest.h>

#include <string>
#include <string_view>

#include "boot/bt_health_section.hpp"
#include "boot_shell/nvs_blob_store.hpp"
#include "boot_shell/nvs_bt_profile_memo.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "bt1058/bt_settings_constants.hpp"
#include "bt_service_rig.hpp"
#include "fake_esp_nvs_api.hpp"

namespace {

using boot::BtStatus;
using bt1058::AnalogState;
using bt1058_test::Firmware;
using bt1058_test::Memory;
using bt1058_test::ModuleModel;
using bt1058_test::Roles;
using bt1058_test::ServiceFixture;

constexpr std::string_view kProfileGet = "AT+PROFILE\r\n";
constexpr std::string_view kProfileSet = bt1058::kAtProfileSetSource;
constexpr std::string_view kReboot = "AT+REBOOT\r\n";

/// A module with this firmware and right settings.
// uses-cert: stamp GOLD 0DFC-E83A-2DD8-53AF
ModuleModel module(Firmware firmware, Memory memory = Memory::Keeps)
{
    return ModuleModel(bt1058_test::rightSettings(), memory,
                       std::move(firmware));
}

// uses-cert: stamp GOLD E9E2-1889-966B-0E75
class ProfileFixture : public ServiceFixture {
protected:
    /// Powers up with this module and lets everything settle.
    // uses-cert: stamp GOLD 8BE8-B1E2-1E0F-AE96
    void run(ModuleModel& model)
    {
        startWith(model, bt1058_test::kManySteps);
    }

    /// Cuts the supply and powers up again.
    // uses-cert: stamp GOLD 344F-A663-83D2-5EAB
    void powerCycle(ModuleModel& model)
    {
        board_.analog.state = AnalogState::Off;
        step();
        board_.analog.state = AnalogState::On;
        run(model);
    }
};

/// Read equal to the expected value: nothing written, nothing saved.
// uses-cert: stamp GOLD 7983-E12B-E742-DACC
TEST_F(ProfileFixture, ASourceIsNeitherWrittenNorSaved)
{
    Firmware source = bt1058_test::v212();
    source.profile = bt1058_test::sourceProfile();
    auto model = module(source);
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kProfileGet), 1);
    EXPECT_EQ(count(kProfileSet), 0);
    EXPECT_TRUE(memo_.first.empty());
}

/// Read different: the old value is saved and shown, then written once.
// uses-cert: stamp GOLD 3EFC-3600-160D-303C
TEST_F(ProfileFixture, ADifferentValueIsSavedAndWrittenOnce)
{
    auto model = module(bt1058_test::v212());
    run(model);
    EXPECT_EQ(status(), BtStatus::Ready);
    EXPECT_EQ(count(kProfileSet), 1);
    EXPECT_EQ(memo_.first, "171");
    EXPECT_EQ(board_.cell.profileBefore(), "171");
}

/// Read ERROR, known or unknown version: nothing written.
// uses-cert: stamp GOLD 9C52-960B-60AA-BE07
TEST_F(ProfileFixture, ARefusedReadWritesNothing)
{
    auto model = module(bt1058_test::v900(Roles::Neither));
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(kProfileGet), 1);
    EXPECT_EQ(count(kProfileSet), 0);
    EXPECT_TRUE(memo_.first.empty());
}

/// Wrong value read after the write and the reboot: unsupported, and no
/// other write until the next power-up.
// uses-cert: stamp GOLD D1E3-D552-689D-509D
TEST_F(ProfileFixture, AWrongReadAfterTheWriteStopsUntilPowerUp)
{
    auto model = module(bt1058_test::v212(), Memory::Forgets);
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    converse(model, bt1058_test::kManySteps);
    EXPECT_EQ(count(kProfileSet), 1);
    EXPECT_EQ(count(kReboot), 1);
}

/// The value saved the first time is not written over.
// uses-cert: stamp GOLD A742-D6E4-7743-A0AF
TEST_F(ProfileFixture, TheSavedValueIsKeptOnTheSecondPowerUp)
{
    auto model = module(bt1058_test::v212(), Memory::Forgets);
    run(model);
    Firmware other = bt1058_test::v212();
    other.profile = "5";
    auto changed = module(other);
    powerCycle(changed);
    EXPECT_EQ(count(kProfileSet), 2);
    EXPECT_EQ(memo_.first, "171");
    EXPECT_EQ(board_.cell.profileBefore(), "171");
}

/// A value saved by an earlier boot is shown without any write.
// uses-cert: stamp GOLD E5F9-DC57-6E72-75DE
TEST_F(ProfileFixture, AnEarlierSavedValueIsShown)
{
    memo_.first = "171";
    ModuleModel model;
    run(model);
    EXPECT_EQ(board_.cell.profileBefore(), "171");
}

/// The value cannot be saved: PROFILE is not written.
// uses-cert: stamp GOLD 248E-2F52-C3DA-ED39
TEST_F(ProfileFixture, WithoutASavedValueNothingIsWritten)
{
    memo_.broken = true;
    auto model = module(bt1058_test::v212());
    run(model);
    EXPECT_EQ(status(), BtStatus::RoleUnsupported);
    EXPECT_EQ(count(kProfileSet), 0);
}

/// The health card carries the value to put back.
// uses-cert: stamp GOLD 6872-0E56-A39A-C5F1
TEST(ProfileHealth, ShowsTheValueFromBeforeTheWrite)
{
    boot::BtStatusCell cell;
    cell.reportProfileBefore("171");
    const bt1058::BtListeningCell listening;
    const boot::BtHealthSection section{cell, listening};
    const auto value = section.renderValue();
    ASSERT_TRUE(value.has_value());
    EXPECT_EQ(value->text(),
              R"({"status":"not_started","profile_before":"171",)"
              R"("i2s_rate_hz":null,"a2dp_rate_hz":null,"codec":null,)"
              R"("streaming_before_dsp":false,"discarded_lines":0,)"
              R"("speaker":"unknown","speaker_since_ms":null})");
}

// uses-cert: stamp GOLD F7C7-E627-0742-EC4F
class ProfileMemoTest : public ::testing::Test {
protected:
    boot_shell_test::FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kBluetoothNamespace};
    boot_shell::NvsBtProfileMemo memo_{blobs_};
};

/// The first value is stored, the second is not.
// uses-cert: stamp GOLD E326-AD72-22F0-A455
TEST_F(ProfileMemoTest, KeepsTheFirstValueOnly)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("dr_bt"));
    EXPECT_TRUE(memo_.kept().empty());
    EXPECT_TRUE(memo_.keep("171").has_value());
    EXPECT_TRUE(memo_.keep("5").has_value());
    boot_shell::NvsBtProfileMemo again{blobs_};
    EXPECT_EQ(again.kept(), "171");
}

/// A store that refuses is reported.
// uses-cert: stamp GOLD 41D6-2A6C-E7CA-3FD3
TEST_F(ProfileMemoTest, AStoreThatRefusesIsReported)
{
    boot_shell::NvsBlobStore foreign{nvs_, "other"};
    boot_shell::NvsBtProfileMemo memo{foreign};
    EXPECT_FALSE(memo.keep("171").has_value());
}

}  // namespace
