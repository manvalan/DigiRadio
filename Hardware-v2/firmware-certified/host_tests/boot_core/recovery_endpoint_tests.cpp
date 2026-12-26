// uses-cert: stamp-file GOLD D21E-7209-0A9F-B55D
/// @file
/// Host tests of the recovery endpoint that boots the safe image on request.

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/recovery_endpoint.hpp"
#include "boot/slot_info.hpp"
#include "fake_safe_switch_note.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// Body of an answer that the installer is rewriting the slot.
constexpr char kInstallingBody[] =
    "{\"error\":\"recovery_installing\","
    "\"message\":\"installazione del recupero in corso: riprova dopo\"}";

/// The stages from the first erase until the slot is read back.
constexpr boot::InstallStage kRewritingStages[] = {
    boot::InstallStage::Erasing,  boot::InstallStage::Writing,
    boot::InstallStage::Sealing,  boot::InstallStage::Checking,
    boot::InstallStage::Recording, boot::InstallStage::Restoring};

/// Every other stage.
constexpr boot::InstallStage kOtherStages[] = {
    boot::InstallStage::Idle,     boot::InstallStage::Fetching,
    boot::InstallStage::Verified, boot::InstallStage::Done,
    boot::InstallStage::Failed,   boot::InstallStage::Retrying};

/// Body of an answer that the board restarts into the safe image.
constexpr char kRestartingBody[] = "{\"status\":\"restarting\"}";

/// Request of the given method to the recovery path.
// uses-cert: stamp GOLD FBCA-9FF3-9386-3655
boot::HttpRequest requestWith(boot::HttpMethod method)
{
    return boot::HttpRequest{method, boot::kRecoveryPath, {}};
}

}  // namespace

/// Fixture of the recovery endpoint on a board whose slots the test sets up.
// uses-cert: stamp GOLD DD77-6A13-F963-99DC
class RecoveryEndpointTest : public ::testing::Test {
protected:
    /// Board in which the production image runs and the safe image is idle.
    // uses-cert: stamp GOLD FBD9-29F9-CDEE-0C72
    void setUpSafeIdle() { fakes::arrangeProductionRunningBesideSafe(slots_); }

    /// Sends a POST to the recovery path.
    // uses-cert: stamp GOLD 9695-CF2C-3428-5A7E
    boot::HttpResponse post()
    {
        return endpoint_.handle(requestWith(boot::HttpMethod::Post));
    }

    fakes::CallLog log_;
    fakes::FakeSlotTable slots_{log_};
    fakes::FakeBootControl control_{log_};
    fakes::FakeSafeSwitchNote note_{log_};
    boot::InstallStatusCell install_;
    boot::SafeSlotArbiter arbiter_;
    boot::RecoveryEndpoint endpoint_{slots_, control_, install_,
                                     {arbiter_, note_}};
};

/// With an idle safe image, the board boots it and restarts after the answer.
// uses-cert: stamp GOLD E2BE-F547-9ECC-B505
TEST_F(RecoveryEndpointTest, IdleSafeImageIsBootedAndRestarts)
{
    setUpSafeIdle();
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, kRestartingBody);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 1U);
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// With no safe image on the flash the answer is 409 and nothing boots.
// uses-cert: stamp GOLD D150-2C81-0DFE-11D3
TEST_F(RecoveryEndpointTest, NoSafeImageIsConflict)
{
    slots_.setRunning(kFirstSlot);
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    slots_.setContent(kSecondSlot, boot::SlotContent::Empty);
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body,
              "{\"error\":\"no_safe_image\","
              "\"message\":\"nessuna immagine sicura da avviare\"}");
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// The safe image that already runs is not booted again.
// uses-cert: stamp GOLD 795E-A91D-024C-B3AA
TEST_F(RecoveryEndpointTest, RunningSafeImageIsNotBootedAgain)
{
    slots_.setRunning(kSecondSlot);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    EXPECT_EQ(post().status, boot::HttpStatus::Conflict);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A slot that cannot be read gives 500 and nothing boots.
// uses-cert: stamp GOLD A8A7-28A1-5EC5-F30B
TEST_F(RecoveryEndpointTest, UnreadableSlotIsInternalError)
{
    setUpSafeIdle();
    slots_.failRead(kFirstSlot);
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// A refused slot selection gives 500 and no restart.
// uses-cert: stamp GOLD 0E2C-05D8-B89D-18E9
TEST_F(RecoveryEndpointTest, FailedSelectionIsInternalErrorWithoutRestart)
{
    setUpSafeIdle();
    control_.failSelect();
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Only POST asks for the safe image; any other method is not served.
// uses-cert: stamp GOLD 1806-A8C9-5998-DA59
TEST_F(RecoveryEndpointTest, GetIsNotServed)
{
    setUpSafeIdle();
    const boot::HttpResponse response =
        endpoint_.handle(requestWith(boot::HttpMethod::Get));
    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A PUT does not ask for the safe image.
// uses-cert: stamp GOLD C5FB-E737-F43A-9AE6
TEST_F(RecoveryEndpointTest, PutIsNotServed)
{
    setUpSafeIdle();
    const boot::HttpResponse response =
        endpoint_.handle(requestWith(boot::HttpMethod::Put));
    EXPECT_EQ(response.status, boot::HttpStatus::NotFound);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// With a restart pending, the safe image is not selected and no second
/// restart is asked.
// uses-cert: stamp GOLD DE7C-6CAF-66F6-DBD5
TEST_F(RecoveryEndpointTest, PendingRestartIsConflict)
{
    setUpSafeIdle();
    control_.setRestartState(boot::RestartState::Scheduled);
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_NE(response.body.find("restart_pending"), std::string::npos);
    EXPECT_TRUE(log_.calls().empty());
}

/// From the first erase the slot is no image to boot, marked or not.
// uses-cert: stamp GOLD ED4B-732B-B5B4-184D
TEST_F(RecoveryEndpointTest, ASlotBeingRewrittenIsNotBooted)
{
    setUpSafeIdle();
    for (const boot::InstallStage stage : kRewritingStages) {
        install_.set({stage, std::nullopt, boot::CardSlot::Unknown});

        const boot::HttpResponse response = post();

        EXPECT_EQ(response.status, boot::HttpStatus::Conflict)
            << nameOf(stage);
        EXPECT_EQ(response.body, kInstallingBody) << nameOf(stage);
    }
    EXPECT_TRUE(log_.calls().empty());
}

/// While the slot is intact, or the installer rests, the request restarts.
// uses-cert: stamp GOLD 487C-FBBD-274E-96E8
TEST_F(RecoveryEndpointTest, AnIntactSlotIsBootedWhateverTheInstallerDoes)
{
    setUpSafeIdle();
    for (const boot::InstallStage stage : kOtherStages) {
        fakes::FakeBootControl control{log_};
        boot::SafeSlotArbiter arbiter;
        boot::RecoveryEndpoint endpoint{slots_, control, install_,
                                        {arbiter, note_}};
        install_.set({stage, std::nullopt, boot::CardSlot::Unknown});

        const auto response =
            endpoint.handle(requestWith(boot::HttpMethod::Post));

        EXPECT_EQ(response.body, kRestartingBody) << nameOf(stage);
    }
    EXPECT_EQ(log_.countOf("control.restart"), std::size(kOtherStages));
}

/// The installer takes the slot before its status says so.
// uses-cert: stamp GOLD 7A1E-D2AB-6718-41B5
TEST_F(RecoveryEndpointTest, ASlotTakenForRewriteIsNotChosen)
{
    setUpSafeIdle();
    ASSERT_TRUE(arbiter_.claim(boot::SafeSlotUse::Rewrite));

    const boot::HttpResponse response = post();

    EXPECT_EQ(response.body, kInstallingBody);
    EXPECT_TRUE(log_.calls().empty());
}

/// Nothing was chosen, so the installer may still write.
// uses-cert: stamp GOLD 4FBA-4740-987E-066F
TEST_F(RecoveryEndpointTest, AFailedChoiceGivesTheSlotBack)
{
    setUpSafeIdle();
    control_.failSelect();

    EXPECT_EQ(post().status, boot::HttpStatus::InternalError);

    EXPECT_TRUE(arbiter_.claim(boot::SafeSlotUse::Rewrite));
}

/// A chosen slot stays taken until the board restarts.
// uses-cert: stamp GOLD 69F1-DA9F-9CCF-121F
TEST_F(RecoveryEndpointTest, AChosenSlotStaysTaken)
{
    setUpSafeIdle();

    EXPECT_EQ(post().status, boot::HttpStatus::Ok);

    EXPECT_FALSE(arbiter_.claim(boot::SafeSlotUse::Rewrite));
}
