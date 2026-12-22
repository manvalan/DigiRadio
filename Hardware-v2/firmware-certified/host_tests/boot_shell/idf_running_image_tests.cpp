// uses-cert: stamp-file GOLD 47BE-BB05-CB52-5C3E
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

// uses-cert: stamp GOLD 9D6B-9900-DF9A-5EB8
struct Rig {
    FakeFlash flash;
    FakeEspOtaApi ota{flash, boot_shell::kFirstOtaSubtype};
    FakeEspOtaApi second{
        flash, static_cast<std::uint8_t>(boot_shell::kFirstOtaSubtype + 1)};
    FakeEspOtaApi other{flash, 0};
    FakeEspReleaseApi release;
    boot_shell::IdfRunningImage image{{release, ota, ota}};
};

}  // namespace

// uses-cert: stamp GOLD AE60-68A6-9024-B9E2
TEST(IdfRunningImage, DescribesTheRunningProductionImage)
{
    Rig rig;

    const auto view = rig.image.current();

    ASSERT_TRUE(view.has_value());
    EXPECT_EQ(view->board, api::BoardModel::DigiRadioV2);
    EXPECT_EQ(view->project.text(), "digiradio_certified");
    EXPECT_EQ(view->version.text(), "1.2.0");
    EXPECT_EQ(view->sha256,
              api::ImageDigest{rig.release.digest.value()});
    EXPECT_EQ(view->slot, api::BootSlot::Ota0);
    EXPECT_EQ(view->trial, api::TrialState::Confirmed);
}

// uses-cert: stamp GOLD 23F6-270B-7EAB-D60B
TEST(IdfRunningImage, TheSecondSlotIsOta1)
{
    Rig rig;
    boot_shell::IdfRunningImage image{{rig.release, rig.second, rig.second}};

    EXPECT_EQ(image.current()->slot, api::BootSlot::Ota1);
}

// uses-cert: stamp GOLD 124A-38B6-7548-B4C3
TEST(IdfRunningImage, OnlyAnImageAwaitingItsConfirmIsOnTrial)
{
    Rig rig;
    rig.ota.state.runningImage = boot_shell::kEspOtaImgPendingVerify;

    EXPECT_EQ(rig.image.current()->trial, api::TrialState::Trial);
}

// uses-cert: stamp GOLD 515F-9415-9D96-0303
TEST(IdfRunningImage, AnImageWithoutOtaRecordIsNotOnTrial)
{
    Rig rig;
    rig.ota.state.partitionFaults.imageState = boot_shell::kEspErrNotFound;

    EXPECT_EQ(rig.image.current()->trial, api::TrialState::Confirmed);
}

// uses-cert: stamp GOLD 0CD8-3F48-0AB6-1AAE
TEST(IdfRunningImage, AStateThatCannotBeReadIsNotGuessed)
{
    Rig rig;
    rig.ota.state.partitionFaults.imageState = boot_shell::kEspFail;

    EXPECT_EQ(rig.image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD D8BB-AF7D-FF48-1492
TEST(IdfRunningImage, ASlotThatIsNoOtaSlotIsUnavailable)
{
    Rig rig;
    boot_shell::IdfRunningImage image{{rig.release, rig.other, rig.other}};

    EXPECT_EQ(image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD 9D58-1837-0F6E-7E5C
TEST(IdfRunningImage, NamesThatBreakTheirRulesAreUnavailable)
{
    Rig project;
    project.release.names.project.clear();
    Rig version;
    version.release.names.version = "1\n";

    EXPECT_EQ(project.image.current().error(), PortFailure::Unavailable);
    EXPECT_EQ(version.image.current().error(), PortFailure::Unavailable);
}

// uses-cert: stamp GOLD A5B3-2CF5-2B5B-FAB6
TEST(IdfRunningImage, TheDigestIsComputedOnce)
{
    Rig rig;

    ASSERT_TRUE(rig.image.current().has_value());
    ASSERT_TRUE(rig.image.current().has_value());

    EXPECT_EQ(rig.release.digests.count, 1);
}

// uses-cert: stamp GOLD 4383-3954-3035-02D9
TEST(IdfRunningImage, AFailedDigestIsAskedAgain)
{
    Rig rig;
    const auto good = rig.release.digest;
    rig.release.digest = std::unexpected(boot_shell::kEspFail);

    EXPECT_EQ(rig.image.current().error(), PortFailure::Unavailable);
    rig.release.digest = good;

    EXPECT_TRUE(rig.image.current().has_value());
}
