// uses-cert: stamp-file GOLD CAA9-EB95-0F43-FA86
/// @file
/// The running image over fake seams.
#include <gtest/gtest.h>

#include <array>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/idf_running_image.hpp"
#include "fake_esp_ota_api.hpp"
#include "fake_esp_release_api.hpp"

namespace {

using api::PortFailure;
using boot_shell_test::FakeEspOtaApi;
using boot_shell_test::FakeEspReleaseApi;
using boot_shell_test::FakeFlash;
using boot_shell_test::FakeImageDigest;

// uses-cert: stamp GOLD 7979-155C-18C2-9050
struct Rig {
    FakeFlash flash;
    FakeEspOtaApi ota{flash, boot_shell::kFirstOtaSubtype};
    FakeEspOtaApi second{
        flash, static_cast<std::uint8_t>(boot_shell::kFirstOtaSubtype + 1)};
    FakeEspOtaApi other{flash, 0};
    FakeEspReleaseApi release;
    FakeImageDigest appended;
    boot_shell::IdfRunningImage image{{release, appended, ota, ota}};
};

}  // namespace

// uses-cert: stamp GOLD 4142-59E6-9763-FEB1
TEST(IdfRunningImage, DescribesTheRunningProductionImage)
{
    Rig rig;

    const auto view = rig.image.current();

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->board, api::BoardModel::DigiRadioV2);
    EXPECT_EQ(view->project.text(), "digiradio_certified");
    EXPECT_EQ(view->version.text(), "1.2.0");
    EXPECT_EQ(view->sha256,
              api::ImageDigest{rig.appended.digest.value()});
    EXPECT_EQ(view->elfSha256, rig.release.elf);
    EXPECT_EQ(view->slot, api::BootSlot::Ota0);
    EXPECT_EQ(view->trial, api::TrialState::Confirmed);
}

// uses-cert: stamp GOLD B7DE-F5C7-D08D-74C4
TEST(IdfRunningImage, TheSecondSlotIsOta1)
{
    Rig rig;
    boot_shell::IdfRunningImage image{{rig.release, rig.appended, rig.second,
                                       rig.second}};

    EXPECT_EQ(image.current()->slot, api::BootSlot::Ota1);
}

// uses-cert: stamp GOLD 9F90-D80F-53DA-12B1
TEST(IdfRunningImage, OnlyAnImageAwaitingItsConfirmIsOnTrial)
{
    Rig rig;
    rig.ota.state.runningImage = boot_shell::kEspOtaImgPendingVerify;

    EXPECT_EQ(rig.image.current()->trial, api::TrialState::Trial);
}

// uses-cert: stamp GOLD 0185-62BB-7256-8119
TEST(IdfRunningImage, AnImageWithoutOtaRecordIsNotOnTrial)
{
    Rig rig;
    rig.ota.state.partitionFaults.imageState = boot_shell::kEspErrNotFound;

    EXPECT_EQ(rig.image.current()->trial, api::TrialState::Confirmed);
}

// uses-cert: stamp GOLD A389-1C7C-73CA-FAB6
TEST(IdfRunningImage, AStateThatCannotBeReadIsNotGuessed)
{
    Rig rig;
    rig.ota.state.partitionFaults.imageState = boot_shell::kEspFail;

    EXPECT_EQ(rig.image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 5A17-98BE-5EAB-8868
TEST(IdfRunningImage, ASlotThatIsNoOtaSlotIsUnavailable)
{
    Rig rig;
    boot_shell::IdfRunningImage image{{rig.release, rig.appended, rig.other,
                                       rig.other}};

    EXPECT_EQ(image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 3FCA-231F-A701-A82F
TEST(IdfRunningImage, NamesThatBreakTheirRulesAreUnavailable)
{
    Rig project;
    project.release.names.project.clear();
    Rig version;
    version.release.names.version = "1\n";

    EXPECT_EQ(project.image.current().error(), PortFailure::Unavailable);
    EXPECT_EQ(version.image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 97C9-4EB8-9C89-091B
TEST(IdfRunningImage, TheDigestIsReadOnce)
{
    Rig rig;

    ASSERT_TRUE(rig.image.current().has_value());
    ASSERT_TRUE(rig.image.current().has_value());

    EXPECT_EQ(rig.appended.reads.count, 1);
}

// uses-cert: stamp GOLD 0258-2CC5-A5A9-07C3
TEST(IdfRunningImage, AFailedDigestIsAskedAgain)
{
    Rig rig;
    const auto good = rig.appended.digest;
    rig.appended.digest =
        std::unexpected(boot::BootError::SlotReadFailed);

    EXPECT_EQ(rig.image.current().error(), PortFailure::Unavailable);
    rig.appended.digest = good;

    EXPECT_TRUE(rig.image.current().has_value());
}
