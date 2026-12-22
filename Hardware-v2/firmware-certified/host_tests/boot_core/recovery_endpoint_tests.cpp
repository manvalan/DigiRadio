// uses-cert: stamp-file GOLD 102F-882B-E835-2E39
/// @file
/// Host tests of the recovery endpoint that boots the safe image on request.

#include <cstdint>
#include <string>

#include <gtest/gtest.h>

#include "boot/http_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/recovery_endpoint.hpp"
#include "boot/slot_info.hpp"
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
// uses-cert: stamp GOLD D5D9-C0C8-86F7-EE2C
boot::HttpRequest requestWith(boot::HttpMethod method)
{
    return boot::HttpRequest{method, boot::kRecoveryPath, {}};
}

}  // namespace

/// Fixture of the recovery endpoint on a board whose slots the test sets up.
// uses-cert: stamp GOLD 8D51-FD18-AA38-1717
class RecoveryEndpointTest : public ::testing::Test {
protected:
    /// Board in which the production image runs and the safe image is idle.
    // uses-cert: stamp GOLD D541-4F72-2246-B233
    void setUpSafeIdle() { fakes::arrangeProductionRunningBesideSafe(slots_); }

    /// Sends a POST to the recovery path.
    // uses-cert: stamp GOLD BE7F-5DF5-9943-A54B
    boot::HttpResponse post()
    {
        return endpoint_.handle(requestWith(boot::HttpMethod::Post));
    }

    fakes::CallLog log_;
    fakes::FakeSlotTable slots_{log_};
    fakes::FakeBootControl control_{log_};
    boot::RecoveryEndpoint endpoint_{slots_, control_};
};

/// With an idle safe image, the board boots it and restarts after the answer.
// uses-cert: stamp GOLD E2D3-0C5B-6A01-67EC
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
// uses-cert: stamp GOLD BC46-D18C-73A1-320F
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
// uses-cert: stamp GOLD EE7F-9EE6-C94D-170D
TEST_F(RecoveryEndpointTest, RunningSafeImageIsNotBootedAgain)
{
    slots_.setRunning(kSecondSlot);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    EXPECT_EQ(post().status, boot::HttpStatus::Conflict);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A slot that cannot be read gives 500 and nothing boots.
// uses-cert: stamp GOLD 5947-98B8-8797-A595
TEST_F(RecoveryEndpointTest, UnreadableSlotIsInternalError)
{
    setUpSafeIdle();
    slots_.failRead(kFirstSlot);
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_EQ(log_.countOf("control.selectSlot.1"), 0U);
}

/// A refused slot selection gives 500 and no restart.
// uses-cert: stamp GOLD 7A05-0E7B-0834-8697
TEST_F(RecoveryEndpointTest, FailedSelectionIsInternalErrorWithoutRestart)
{
    setUpSafeIdle();
    control_.failSelect();
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// Only POST asks for the safe image; any other method is not served.
// uses-cert: stamp GOLD 152C-2A43-654C-0E7D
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
// uses-cert: stamp GOLD 939D-49B8-1F28-1AC1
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
// uses-cert: stamp GOLD FD09-41E1-D402-DC20
TEST_F(RecoveryEndpointTest, PendingRestartIsConflict)
{
    setUpSafeIdle();
    control_.setRestartState(boot::RestartState::Scheduled);
    const boot::HttpResponse response = post();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_NE(response.body.find("restart_pending"), std::string::npos);
    EXPECT_TRUE(log_.calls().empty());
}
