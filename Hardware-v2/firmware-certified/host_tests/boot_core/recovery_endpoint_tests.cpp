// uses-cert: stamp-file GOLD 69C3-7D3A-BBEB-7978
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
// uses-cert: stamp GOLD 23FA-2183-4C4A-ECE4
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
    boot::RecoveryEndpoint endpoint_{slots_, control_, note_};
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
