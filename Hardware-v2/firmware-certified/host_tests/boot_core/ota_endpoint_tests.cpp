// uses-cert: stamp-file GOLD D8A8-9197-D5A5-4722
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

/// Body of a refusal while the recovery image is being installed.
constexpr char kRecoveryInstallingBody[] =
    "{\"error\":\"recovery_installing\"}";

/// Everything one upload produced, for the checks that need it.
// uses-cert: stamp GOLD D9A0-BB44-2132-FF13
struct UploadOutcome {
    boot::HttpResponse response;
    std::optional<std::uint8_t> begunSlot;
};

/// One board the OTA endpoint runs on: the slot table, the sink, the boot
/// control and the endpoint over them.
// uses-cert: stamp GOLD F188-FABF-34FD-5F9A
class OtaBoard {
public:
    /// Sets the contents of both slots and the running slot.
    // uses-cert: stamp GOLD 8AF0-C049-6476-D03A
    void arrange(boot::SlotContent first, boot::SlotContent second,
                 std::uint8_t running)
    {
        slots_.setContent(kFirstSlot, first);
        slots_.setContent(kSecondSlot, second);
        slots_.setRunning(running);
    }

    /// Uploads a body whose declared length and carried bytes are given.
    // uses-cert: stamp GOLD 2D4F-406E-DDEA-A233
    boot::HttpResponse upload(std::size_t declared, std::size_t available)
    {
        fakes::FakeBodyReader body(declared, available,
                                   boot_test::kSampleBlockBytes);
        return endpoint_.upload(body);
    }

    /// Uploads a body that carries the sample firmware bytes.
    // uses-cert: stamp GOLD CEF0-000A-7E8B-9D8D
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
// uses-cert: stamp GOLD 5BC1-6EF1-FE1B-396D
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
// uses-cert: stamp GOLD 42CE-1381-8527-AE6E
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
// uses-cert: stamp GOLD C46D-BA66-12A2-495B
class OtaEndpointTest : public ::testing::Test, public OtaBoard {
protected:
    /// Board in which the safe image runs and slot 0 is empty.
    // uses-cert: stamp GOLD F726-E0DC-72B3-6F26
    void setUpSafeRunning() { fakes::arrangeSafeRunning(slots_); }

    /// Board in which the production image runs beside the safe image.
    // uses-cert: stamp GOLD 0215-FA84-331A-FC4C
    void setUpProductionRunningBesideSafe()
    {
        fakes::arrangeProductionRunningBesideSafe(slots_);
    }
};

/// From the safe image the production image goes to the other slot, and that
/// slot is booted after the bytes are stored.
// uses-cert: stamp GOLD A7AC-35B2-24A3-29B7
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
// uses-cert: stamp GOLD 1662-0739-F084-95A8
TEST_F(OtaEndpointTest, SuccessfulUploadRestartsOnce)
{
    setUpSafeRunning();
    uploadSample();
    EXPECT_EQ(log_.countOf("control.restart"), 1U);
}

/// A production image in the running slot with the safe image beside it is
/// refused, and nothing is written or booted.
// uses-cert: stamp GOLD CC52-6239-D095-188F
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
// uses-cert: stamp GOLD 7B48-CE87-7D7D-35AC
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
// uses-cert: stamp GOLD 7B10-243B-02B8-20D3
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
// uses-cert: stamp GOLD 3F12-69E3-D670-D497
TEST_F(OtaEndpointTest, ZeroLengthIsBadRequest)
{
    setUpSafeRunning();
    const boot::HttpResponse response = upload(kEmptyLength, kEmptyLength);
    EXPECT_EQ(response.status, boot::HttpStatus::BadRequest);
    EXPECT_NE(response.body.find("size_missing"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// An image larger than the slot is refused with 413 before any write.
// uses-cert: stamp GOLD B624-F209-3B25-0E36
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
// uses-cert: stamp GOLD 2625-5EFA-8D3F-ED08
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
// uses-cert: stamp GOLD 5CCB-CC89-4183-156E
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
// uses-cert: stamp GOLD DD8F-1689-2013-2768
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
// uses-cert: stamp GOLD C62D-6B7C-B495-7F4D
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
// uses-cert: stamp GOLD 6357-82A7-C605-48EA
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
// uses-cert: stamp GOLD 6441-CCA9-A04D-43B9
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
// uses-cert: stamp GOLD 3C79-A973-C47D-6DFA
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
// uses-cert: stamp GOLD 07C9-3E79-8888-D8C1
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
// uses-cert: stamp GOLD 7A6D-A6EC-DDE8-6A82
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
// uses-cert: stamp GOLD 2126-5FF9-C5EC-C20A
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
// uses-cert: stamp GOLD B808-11AB-5556-C913
TEST_F(OtaEndpointTest, UploadDuringAnImmediateRestartIsRefused)
{
    setUpSafeRunning();
    control_.setRestartState(boot::RestartState::Immediate);
    EXPECT_EQ(uploadSample().status, boot::HttpStatus::Conflict);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// On a low battery nothing is written: an update cut short by a flat cell
/// would leave half an image.
// uses-cert: stamp GOLD 1841-D571-A2A0-2369
TEST_F(OtaEndpointTest, UploadOnALowBatteryIsRefusedWithoutWrite)
{
    setUpSafeRunning();
    power_.set(boot::UpdatePower::TooLow);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_NE(response.body.find("battery_low"), std::string::npos);
    EXPECT_FALSE(sink_.beganSlot().has_value());
}

/// While the recovery image is being installed the answer says so, before
/// the slots are read: nobody is told to reboot into the slot being written.
// uses-cert: stamp GOLD 6E78-5428-05F2-D8BF
TEST_F(OtaEndpointTest, UploadDuringARecoveryInstallationSaysSo)
{
    setUpProductionRunningBesideSafe();
    sink_.installRecovery();
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body, kRecoveryInstallingBody);
    EXPECT_TRUE(log_.calls().empty());
}

/// An installer that takes the slot right before the begin gets the same
/// answer.
// uses-cert: stamp GOLD 1415-BE04-39C4-42E4
TEST_F(OtaEndpointTest, SlotTakenByTheInstallerAtTheBeginSaysSo)
{
    setUpSafeRunning();
    sink_.failAt(fakes::FakeOtaSink::FailAt::Claim);
    const boot::HttpResponse response = uploadSample();
    EXPECT_EQ(response.status, boot::HttpStatus::Conflict);
    EXPECT_EQ(response.body, kRecoveryInstallingBody);
    EXPECT_EQ(log_.countOf("control.selectSlot.0"), 0U);
}
