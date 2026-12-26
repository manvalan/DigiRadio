// uses-cert: stamp-file GOLD A3D5-2918-C112-796B
/// @file
/// Host tests of SafeRestart while an upload runs: it is the way out of the
/// user, so the update state does not refuse it; only the slot does.

#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "ble_maint/ble_command_router.hpp"
#include "boot/ota_activity_sink.hpp"
#include "boot/recovery_endpoint.hpp"
#include "fake_safe_switch_note.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "recovery_shell/claiming_ota_sink.hpp"
#include "recovery_shell/flash_busy_state.hpp"

namespace {

using boot::HttpStatus;

/// Body of an answer that the board restarts into the safe image.
constexpr char kRestartingBody[] = R"({"status":"restarting"})";

/// Body of an answer that the installer is rewriting the slot.
constexpr char kInstallingBody[] =
    "{\"error\":\"recovery_installing\","
    "\"message\":\"installazione del recupero in corso: riprova dopo\"}";

/// Body of an answer that there is no safe image to boot.
constexpr char kNoSafeBody[] =
    "{\"error\":\"no_safe_image\","
    "\"message\":\"nessuna immagine sicura da avviare\"}";

/// The size declared by the upload begun here.
constexpr core::Size<core::bytes> kOneByte{1};

/// A flash that accepts every image.
// uses-cert: stamp GOLD 2354-FB4C-D6CC-E0DA
class AcceptingSink final : public boot::IOtaSink {
public:
    /// Accepts the image.
    // uses-cert: stamp GOLD E158-E596-5F72-14FD
    std::expected<void, boot::SinkError> begin(boot::SlotNumber,
                                               core::Size<core::bytes>) override
    {
        return {};
    }

    /// Accepts the block.
    // uses-cert: stamp GOLD 0496-C0E4-F5E2-EA80
    std::expected<void, boot::SinkError> write(
        std::span<const std::uint8_t>) override
    {
        return {};
    }

    /// Accepts the end.
    // uses-cert: stamp GOLD D407-CB44-58C1-0490
    std::expected<void, boot::SinkError> finish() override { return {}; }

    /// Nothing to give up.
    // uses-cert: stamp GOLD 47C5-0379-66B1-7043
    void abort() noexcept override {}
};

/// The upload path of the board, wired as the firmware wires it.
// uses-cert: stamp GOLD 9B80-DA65-B66A-FC56
struct Upload {
    AcceptingSink flash;
    boot::OtaActivitySink activity{flash};
    recovery_shell::SlotClaim claim;
    recovery_shell::ClaimingOtaSink sink{activity, claim};
    recovery_shell::FlashBusyState busy{activity, claim};
};

/// The board behind the endpoint, with the calls it received.
// uses-cert: stamp GOLD 7122-3FF1-B0D0-1DAD
struct Board {
    fakes::CallLog log;
    fakes::FakeSlotTable slots{log};
    fakes::FakeBootControl control{log};
    fakes::FakeSafeSwitchNote note{log};
    boot::InstallStatusCell install;
    boot::SafeSlotArbiter arbiter;
};

/// Fixture: the endpoint while an upload has begun and not ended. The slots
/// are the ones the test sets up.
// uses-cert: stamp GOLD F0FE-196A-32AE-34F0
class SafeRestartDuringUpload : public ::testing::Test {
protected:
    /// Begins the upload of an image.
    // uses-cert: stamp GOLD CAAC-BEEB-57FF-1755
    void SetUp() override
    {
        ASSERT_TRUE(upload_.sink.begin(boot::SlotNumber{0}, kOneByte));
        ASSERT_TRUE(upload_.busy.inProgress());
    }

    /// Sends the POST of the recovery path.
    // uses-cert: stamp GOLD EB2F-665A-942F-B653
    boot::HttpResponse post()
    {
        return endpoint_.handle({boot::HttpMethod::Post, {}, {}});
    }

    /// Sends the command of the BLE channel through the router.
    // uses-cert: stamp GOLD 488C-95DD-117D-BD92
    boot::HttpResponse command()
    {
        ble_maint::BleCommandRouter router{
            ble_maint::BleEndpoints{endpoint_, endpoint_, endpoint_}};
        return router.run(commands::CommandId::SafeRestart, {});
    }

    /// Checks the answer and that the board was asked to boot the safe slot.
    // uses-cert: stamp GOLD A283-F969-0B79-42B2
    void expectRestart(const boot::HttpResponse& response) const
    {
        EXPECT_EQ(response.status, HttpStatus::Ok);
        EXPECT_EQ(response.body, kRestartingBody);
        EXPECT_EQ(board_.log.countOf("control.selectSlot.1"), 1U);
        EXPECT_EQ(board_.log.countOf("control.restart"), 1U);
    }

    /// Checks a refusal that boots nothing.
    // uses-cert: stamp GOLD 8F66-3878-3DA4-50B5
    void expectConflict(const boot::HttpResponse& response,
                        std::string_view body) const
    {
        EXPECT_EQ(response.status, HttpStatus::Conflict);
        EXPECT_EQ(response.body, body);
        EXPECT_EQ(board_.log.countOf("control.restart"), 0U);
    }

    Upload upload_;
    Board board_;
    boot::RecoveryEndpoint endpoint_{board_.slots,
                                     board_.control,
                                     board_.install,
                                     {board_.arbiter, board_.note}};
};

}  // namespace

/// Over HTTP the upload does not stop the way to the intact safe image.
// uses-cert: stamp GOLD 8A45-2512-2B04-E65D
TEST_F(SafeRestartDuringUpload, AnIntactSafeSlotIsBooted)
{
    fakes::arrangeProductionRunningBesideSafe(board_.slots);

    expectRestart(post());
}

/// Over BLE neither.
// uses-cert: stamp GOLD 792E-D616-9A90-484D
TEST_F(SafeRestartDuringUpload, TheBleCommandBootsItToo)
{
    fakes::arrangeProductionRunningBesideSafe(board_.slots);

    expectRestart(command());
}

/// The slot being rewritten is refused, upload or not.
// uses-cert: stamp GOLD 5B6A-CCE8-4A4A-FAFF
TEST_F(SafeRestartDuringUpload, ASlotBeingRewrittenIsStillRefused)
{
    fakes::arrangeProductionRunningBesideSafe(board_.slots);
    board_.install.set(
        {boot::InstallStage::Writing, std::nullopt, boot::CardSlot::Unknown});

    expectConflict(post(), kInstallingBody);
}

/// The slot that the arbiter has given away is refused, upload or not.
// uses-cert: stamp GOLD DD16-2280-3CE6-31E0
TEST_F(SafeRestartDuringUpload, ATakenSlotIsStillRefused)
{
    fakes::arrangeProductionRunningBesideSafe(board_.slots);
    ASSERT_TRUE(board_.arbiter.claim(boot::SafeSlotUse::Rewrite));

    expectConflict(post(), kInstallingBody);
}

/// The slots of a board that accepts an upload: it already runs the safe
/// image, which is not booted again.
// uses-cert: stamp GOLD B142-0220-D7D2-D4D4
TEST_F(SafeRestartDuringUpload, FromTheSafeImageThereIsNothingToBoot)
{
    fakes::arrangeSafeRunning(board_.slots);

    expectConflict(post(), kNoSafeBody);
}
