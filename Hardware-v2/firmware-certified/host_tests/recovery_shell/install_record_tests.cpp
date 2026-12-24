// uses-cert: stamp-file GOLD C7EA-7B87-0A22-9890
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

// uses-cert: stamp GOLD B914-8253-D81E-F141
struct Rig {
    boot_shell_test::FakeEspNvsApi nvs;
    boot_shell::NvsBlobStore blobs{nvs,
                                   boot_shell::kRecoveryInstallNamespace};
    recovery_shell::NvsInstallRecord record{blobs};
    recovery::InstallRecord kept = recovery_test::recordOf(
        recovery_test::offeredDigest(), kTries,
        recovery::InstallStage::Erasing);

    /// The stored bytes of the record.
    // uses-cert: stamp GOLD 09DD-8407-BDE0-E377
    std::vector<std::uint8_t>& stored()
    {
        return nvs.state.blobs.values.begin()->second;
    }
};

}  // namespace

// uses-cert: stamp GOLD 226F-7E15-892E-2EFA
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

// uses-cert: stamp GOLD 9F59-5AA0-A50D-2B16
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

// uses-cert: stamp GOLD 4AB4-CCEC-030E-E137
TEST(NvsInstallRecord, KeepsNoOldImageWhenThereWasNone)
{
    Rig rig;

    ASSERT_TRUE(rig.record.save(rig.kept));

    EXPECT_FALSE(rig.record.read()->previous.has_value());
}

// uses-cert: stamp GOLD F09C-C39E-584B-2925
TEST(NvsInstallRecord, HasNothingBeforeTheFirstSave)
{
    Rig rig;

    EXPECT_FALSE(rig.record.read().has_value());
}

// uses-cert: stamp GOLD EF4A-342C-9BA4-8298
TEST(NvsInstallRecord, DoesNotReadWhatItWouldNotWrite)
{
    Rig rig;
    ASSERT_TRUE(rig.record.save(rig.kept));

    rig.stored()[recovery_shell::kRecordStageAt] = kUnknownStage;
    EXPECT_FALSE(rig.record.read().has_value());

    rig.stored().pop_back();
    EXPECT_FALSE(rig.record.read().has_value());
}

// uses-cert: stamp GOLD E31C-1077-AF23-6930
TEST(NvsInstallRecord, AFailedSaveIsTold)
{
    Rig rig;
    rig.nvs.state.faults.commit = boot_shell::kEspFail;

    EXPECT_FALSE(rig.record.save(rig.kept));
}
