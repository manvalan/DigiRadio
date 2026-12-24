// uses-cert: stamp-file GOLD 680F-BDDE-5D43-3995
/// @file
/// The record of the installation across restarts.

#include <gtest/gtest.h>

#include "../recovery_core/install_fixtures.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "fake_esp_nvs_api.hpp"
#include "recovery_shell/nvs_install_record.hpp"
#include "recovery_shell/recovery_shell_constants.hpp"
#include "recovery_shell_test_constants.hpp"

namespace {

using namespace recovery_shell_test;

// uses-cert: stamp GOLD F240-B38B-9ED2-48FD
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    boot_shell::NvsBlobStore blobs{nvs,
                                   boot_shell::kRecoveryInstallNamespace};
    recovery_shell::NvsInstallRecord record{blobs};
    recovery::InstallRecord kept = recovery_test::recordOf(
        recovery_test::offeredDigest(), kTries,
        recovery::InstallStage::Erasing);

    /// The stored bytes of the record.
    // uses-cert: stamp GOLD 6072-8A83-66A0-CFC4
    std::vector<std::uint8_t>& stored()
    {
        return nvs.state.blobs.values.begin()->second;
    }
};

}  // namespace

// uses-cert: stamp GOLD 40B9-33CE-D349-A486
TEST(NvsInstallRecord, ReadsWhatItSaved)
{
    Rig rig;

    ASSERT_TRUE(rig.record.save(rig.kept));
    const auto read = rig.record.read();

    ASSERT_TRUE(read.has_value());
    EXPECT_EQ(read->digest, rig.kept.digest);
    EXPECT_EQ(read->attempts.value(), kTries);
    EXPECT_EQ(read->stage, recovery::InstallStage::Erasing);
}

// uses-cert: stamp GOLD 7D1F-6548-4746-6834
TEST(NvsInstallRecord, ReadsTheOldImageOfTheSlot)
{
    Rig rig;
    rig.kept.previous = recovery::OldImage{
        recovery::ImageSize::make(core::Size<core::bytes>{kDigestedBytes})
            .value(),
        recovery_test::otherDigest()};

    ASSERT_TRUE(rig.record.save(rig.kept));
    const auto read = rig.record.read();

    ASSERT_TRUE(read && read->previous);
    EXPECT_EQ(read->previous->size.value().value(), kDigestedBytes);
    EXPECT_EQ(read->previous->digest, recovery_test::otherDigest());
}

// uses-cert: stamp GOLD 2916-002E-6745-6094
TEST(NvsInstallRecord, KeepsNoOldImageWhenThereWasNone)
{
    Rig rig;

    ASSERT_TRUE(rig.record.save(rig.kept));

    EXPECT_FALSE(rig.record.read()->previous.has_value());
}

// uses-cert: stamp GOLD A384-675A-F81A-81B7
TEST(NvsInstallRecord, HasNothingBeforeTheFirstSave)
{
    Rig rig;

    EXPECT_FALSE(rig.record.read().has_value());
}

// uses-cert: stamp GOLD E430-97CA-F4EC-0FC4
TEST(NvsInstallRecord, DoesNotReadWhatItWouldNotWrite)
{
    Rig rig;
    ASSERT_TRUE(rig.record.save(rig.kept));

    rig.stored()[recovery_shell::kRecordStageAt] = kUnknownStage;
    EXPECT_FALSE(rig.record.read().has_value());

    rig.stored().pop_back();
    EXPECT_FALSE(rig.record.read().has_value());
}

// uses-cert: stamp GOLD B480-A67B-9A2C-32CB
TEST(NvsInstallRecord, AFailedSaveIsTold)
{
    Rig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;

    EXPECT_FALSE(rig.record.save(rig.kept));
}
