// uses-cert: stamp-file GOLD FE5D-A856-B173-8B9C
/// @file
/// Host tests of the OTA endpoint: slot choice, streaming, error answers and
/// the rule that the safe image is never written.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "boot/boot_constants.hpp"
#include "boot/http_types.hpp"
#include "boot/ota_endpoint.hpp"
#include "boot/partition_constants.hpp"
#include "boot/slot_info.hpp"
#include "fake_update_power.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "test_constants.hpp"

namespace {

/// Index of the first OTA slot.
constexpr std::uint8_t kFirstSlot = 0;

/// Index of the second OTA slot.
constexpr std::uint8_t kSecondSlot = 1;

/// Length of the body that declares a slot-sized image of zero bytes.
constexpr std::size_t kEmptyLength = 0;

/// Length of the upload that the slot cannot hold.
constexpr auto kTooLargeLength =
    static_cast<std::size_t>(boot::kOtaSlotCapacityBytes.value() + 1);

/// Body of a refusal because the production image runs.
constexpr char kRebootIntoSafeBody[] =
    "{\"error\":\"reboot_into_safe_first\"}";

/// Body of an accepted image, as the legacy firmware.
constexpr char kStoredBody[] = R"({"status":"stored","reboot_sec":3})";

/// Body of a refusal because a restart is already pending.
constexpr char kRestartPendingBody[] =
    "{\"error\":\"restart_pending\","
    "\"message\":\"riavvio già programmato\"}";

/// Everything one upload produced, for the checks that need it.
// uses-cert: stamp GOLD 8B44-A234-6CC9-3F0B
struct UploadOutcome {
    boot::HttpResponse response;
    std::optional<std::uint8_t> begunSlot;
};

/// One board the OTA endpoint runs on: the slot table, the sink, the boot
/// control and the endpoint over them.
// uses-cert: stamp GOLD A895-8E83-87B9-454D
class OtaBoard {
public:
    /// Sets the contents of both slots and the running slot.
    // uses-cert: stamp GOLD 8F15-83C8-8E3B-2DA1
    void arrange(boot::SlotContent first, boot::SlotContent second,
                 std::uint8_t running)
    {
        slots_.setContent(kFirstSlot, first);
        slots_.setContent(kSecondSlot, second);
        slots_.setRunning(running);
    }

    /// Uploads a body whose declared length and carried bytes are given.
    // uses-cert: stamp GOLD 6841-1C8A-557A-5E62
    boot::HttpResponse upload(std::size_t declared, std::size_t available)
    {
        fakes::FakeBodyReader body(declared, available,
                                   boot_test::kSampleBlockBytes);
        return endpoint_.upload(body);
    }

    /// Uploads a body that carries the sample firmware bytes.
    // uses-cert: stamp GOLD C180-E646-329D-CD9C
    boot::HttpResponse uploadSample()
    {
        return upload(boot_test::kSampleBodyBytes,
                      boot_test::kSampleBodyBytes);
    }

    fakes::CallLog log_;
    fakes::FakeSlotTable slots_{log_};
    fakes::FakeOtaSink sink_{log_};
    fakes::FakeBootControl control_{log_};
    fakes::FakeUpdatePower power_;
    boot::OtaEndpoint endpoint_{slots_, sink_, control_, power_};
};

/// Runs one upload on a board with the given slot contents.
// uses-cert: stamp GOLD A4AB-E9B2-A68D-1C04
UploadOutcome uploadOn(boot::SlotContent first, boot::SlotContent second,
                       std::uint8_t running)
{
    OtaBoard board;
    board.arrange(first, second, running);
    const boot::HttpResponse response = board.uploadSample();
    return UploadOutcome{response, board.sink_.beganSlot()};
}

/// Checks that a write, if one began, never goes to the safe image or to the
/// slot that runs now.
// uses-cert: stamp GOLD 89B9-5710-9156-96A6
void expectNoSafeWrite(boot::SlotContent first, boot::SlotContent second,
                       std::uint8_t running)
{
    const UploadOutcome outcome = uploadOn(first, second, running);
    if (!outcome.begunSlot) {
        return;
    }
    const boot::SlotContent written =
        *outcome.begunSlot == kFirstSlot ? first : second;
    EXPECT_NE(written, boot::SlotContent::Safe);
    EXPECT_NE(*outcome.begunSlot, running);
}

}  // namespace

/// Fixture of an OTA endpoint on a board whose slots the test sets up.
// uses-cert: stamp GOLD CBFB-DE9F-F15E-7796
class OtaEndpointTest : public ::testing::Test, public OtaBoard {
protected:
    /// Board in which the safe image runs and slot 0 is empty.
    // uses-cert: stamp GOLD B82A-4AFD-AA4E-A6BF
    void setUpSafeRunning() { fakes::arrangeSafeRunning(slots_); }

    /// Board in which the production image runs beside the safe image.
    // uses-cert: stamp GOLD EF13-8E5F-498C-AA13
    void setUpProductionRunningBesideSafe()
    {
        fakes::arrangeProductionRunningBesideSafe(slots_);
    }
};

/// From the safe image the production image goes to the other slot, and that
/// slot is booted after the bytes are stored.
// uses-cert: stamp GOLD 4823-D9B8-6DD0-70F2
TEST_F(OtaEndpointTest, UploadFromSafeImageWritesTheOtherSlotAndBootsIt)
{
    setUpSafeRunning();
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Ok);
    EXPECT_EQ(response.body, kStoredBody);
    EXPECT_EQ(sink_.beganSlot(), std::optional<std::uint8_t>(kFirstSlot));
    EXPECT_EQ(sink_.storedBytes(), boot_test::kSampleBodyBytes);
    EXPECT_TRUE(sink_.finished());
    EXPECT_LT(log_.indexOf("sink.finish"),
              log_.indexOf("control.selectSlot.0"));
    EXPECT_LT(log_.indexOf("control.selectSlot.0"),
              log_.indexOf("control.restart"));
}

/// A successful upload restarts the board exactly once.
// uses-cert: stamp GOLD F2DC-2D65-B709-A7E8
TEST_F(OtaEndpointTest, SuccessfulUploadRestartsOnce)
{
    setUpSafeRunning();
    uploadSample();
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// A production image in the running slot with the safe image beside it is
/// refused, and nothing is written or booted.
// uses-cert: stamp GOLD 4E13-A5AA-5D96-359D
TEST_F(OtaEndpointTest, ProductionRunningBesideSafeIsRefusedWithoutWrite)
{
    setUpProductionRunningBesideSafe();
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body, kRebootIntoSafeBody);
    EXPECT_FALSE(sink_.beganSlot().has_value());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
    EXPECT_EQ(log_.countOf("control.restart"), 0U);
}

/// A production image with no safe image reachable is refused the same way.
// uses-cert: stamp GOLD 8439-5AEA-F2DD-B627
TEST_F(OtaEndpointTest, ProductionRunningWithoutSafeIsRefused)
{
    slots_.setRunning(kFirstSlot);
    slots_.setContent(kFirstSlot, boot::SlotContent::Production);
    slots_.setContent(kSecondSlot, boot::SlotContent::Production);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body, kRebootIntoSafeBody);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// Two safe images leave no slot that may be written, so the upload is refused.
// uses-cert: stamp GOLD C833-3AEA-8625-5B1B
TEST_F(OtaEndpointTest, TwoSafeImagesAreRefused)
{
    slots_.setRunning(kFirstSlot);
    slots_.setContent(kFirstSlot, boot::SlotContent::Safe);
    slots_.setContent(kSecondSlot, boot::SlotContent::Safe);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// A declared length of zero is a bad request and reaches no sink.
// uses-cert: stamp GOLD 73D3-13E8-0E70-9FAB
TEST_F(OtaEndpointTest, ZeroLengthIsBadRequest)
{
    setUpSafeRunning();
    const boot::HttpResponse response = upload(kEmptyLength, kEmptyLength);
    EXPECT_EQ(response.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(response.body.find("size_missing"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// An image larger than the slot is refused with 413 before any write.
// uses-cert: stamp GOLD AC57-2D1E-7227-220F
TEST_F(OtaEndpointTest, LengthAboveSlotCapacityIsPayloadTooLarge)
{
    setUpSafeRunning();
    const boot::HttpResponse response =
        upload(kTooLargeLength, boot_test::kSampleBodyBytes);
    EXPECT_EQ(response.status, boot::HttpStatus::PayloadTooLarge);
    EXPECT_FALSE(sink_.beganSlot().has_value());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A sink that cannot begin the slot gives 500 and boots nothing.
// uses-cert: stamp GOLD F856-85A8-C653-9526
TEST_F(OtaEndpointTest, SinkFailingAtBeginIsInternalError)
{
    setUpSafeRunning();
    sink_.failAt(fakes::FakeOtaSink::FailAt::Begin);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_NE(response.body.find("write_failed"), std::string::npos);
    EXPECT_TRUE(sink_.aborted());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A sink that fails while storing a block aborts and boots nothing.
// uses-cert: stamp GOLD FDEE-28DE-35E6-3C19
TEST_F(OtaEndpointTest, SinkFailingAtWriteAbortsWithoutBooting)
{
    setUpSafeRunning();
    sink_.failAt(fakes::FakeOtaSink::FailAt::Write);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_TRUE(sink_.aborted());
    EXPECT_FALSE(sink_.finished());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A sink that fails to finish the image gives 500 and boots nothing.
// uses-cert: stamp GOLD 65C5-6182-41C8-C2D1
TEST_F(OtaEndpointTest, SinkFailingAtFinishIsInternalError)
{
    setUpSafeRunning();
    sink_.failAt(fakes::FakeOtaSink::FailAt::Finish);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_TRUE(sink_.aborted());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A body cut off in the middle aborts the transfer and boots nothing.
// uses-cert: stamp GOLD 1D9C-001F-4140-B895
TEST_F(OtaEndpointTest, InterruptedBodyAbortsWithoutBooting)
{
    setUpSafeRunning();
    fakes::FakeBodyReader body(boot_test::kSampleBodyBytes,
                               boot_test::kSampleBodyBytes,
                               boot_test::kSampleBlockBytes);
    body.failAfter(boot_test::kBodyFailsAfterBytes);
    const boot::HttpResponse response = endpoint_.upload(body);
    EXPECT_EQ(response.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(response.body.find("body_incomplete"), std::string::npos);
    EXPECT_TRUE(sink_.aborted());
    EXPECT_FALSE(sink_.finished());
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A body shorter than declared is incomplete: nothing is booted.
// uses-cert: stamp GOLD 7056-5345-D218-E691
TEST_F(OtaEndpointTest, ShortBodyIsIncompleteAndNotBooted)
{
    setUpSafeRunning();
    const boot::HttpResponse response =
        upload(boot_test::kSampleBodyBytes, boot_test::kShortBodyBytes);
    EXPECT_EQ(response.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(response.body.find("body_incomplete"), std::string::npos);
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// A body longer than declared overruns the declared size: 400, no boot.
// uses-cert: stamp GOLD AD87-73A1-92D8-B14D
TEST_F(OtaEndpointTest, LongBodyOverrunsDeclaredSize)
{
    setUpSafeRunning();
    const boot::HttpResponse response =
        upload(boot_test::kSampleBodyBytes, boot_test::kLongBodyBytes);
    EXPECT_EQ(response.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(response.body.find("body_overrun"), std::string::npos);
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}

/// If the target stops being writable between the two reads it is refused.
// uses-cert: stamp GOLD 2C8C-490F-793B-5ABE
TEST_F(OtaEndpointTest, TargetChangedBetweenReadsIsRefused)
{
    setUpSafeRunning();
    slots_.changeAfterNextRead(kFirstSlot, boot::SlotContent::Safe);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_NE(response.body.find("target_changed"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// A slot that cannot be read gives 500 and is never written.
// uses-cert: stamp GOLD 1F2A-79E1-6974-F158
TEST_F(OtaEndpointTest, UnreadableSlotIsInternalError)
{
    setUpSafeRunning();
    slots_.failRead(kFirstSlot);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::InternalError);
    EXPECT_NE(response.body.find("slot_table_failed"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// In every combination of slot contents and running slot, the sink only
/// ever begins a slot that is neither the safe image nor the running one.
// uses-cert: stamp GOLD 6A5E-5E8A-4703-1078
TEST_F(OtaEndpointTest, SafeSlotIsNeverWrittenInAnyCombination)
{
    const auto contents = std::to_array<boot::SlotContent>(
        {boot::SlotContent::Empty, boot::SlotContent::Production,
         boot::SlotContent::Safe});
    for (const auto first : contents) {
        for (const auto second : contents) {
            for (std::uint8_t running = 0; running < boot::kOtaSlotCount;
                 ++running) {
                expectNoSafeWrite(first, second, running);
            }
        }
    }
}

/// Once an upload has programmed the restart, another one is refused and
/// reaches neither the sink nor the boot selection.
// uses-cert: stamp GOLD 08F5-F9DA-B409-43C2
TEST_F(OtaEndpointTest, SecondUploadAfterASuccessIsRefusedWithoutWrite)
{
    setUpSafeRunning();
    ASSERT_EQ(uploadSample().status, boot::HttpStatus::Ok);
    const std::size_t calls = log_.calls().size();
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body, kRestartPendingBody);
    EXPECT_EQ(log_.calls().size(), calls);
}

/// A restart that could not get its task is pending all the same.
// uses-cert: stamp GOLD DC9C-F808-BC2C-E680
TEST_F(OtaEndpointTest, UploadDuringAnImmediateRestartIsRefused)
{
    setUpSafeRunning();
    control_.setRestartState(boot::RestartState::Immediate);
    EXPECT_EQ(uploadSample().status, boot::HttpStatus::Conflict);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// On a low battery nothing is written: an update cut short by a flat cell
/// would leave half an image.
// uses-cert: stamp GOLD 882A-2448-6B05-D0D5
TEST_F(OtaEndpointTest, UploadOnALowBatteryIsRefusedWithoutWrite)
{
    setUpSafeRunning();
    power_.set(boot::UpdatePower::TooLow);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_NE(response.body.find("battery_low"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}
