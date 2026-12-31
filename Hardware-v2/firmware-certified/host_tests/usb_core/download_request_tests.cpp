// uses-cert: stamp-file GOLD DE59-EAEA-4AD2-C6D6
/// @file
/// Host tests of the request of the ROM download, over a fake gate and a
/// fake reboot.

#include <gtest/gtest.h>

#include <cstddef>

#include "usb/download_request.hpp"
#include "usb/usb_constants.hpp"

using usb::DownloadOutcome;
using usb::LineCommand;

namespace {

/// A gate that answers what the test sets: false during an OTA or a write
/// of the flash.
// uses-cert: stamp GOLD 15EF-8760-C466-73B1
class SetGate final : public usb::IDownloadGate {
public:
    /// The answer set.
    // uses-cert: stamp GOLD 9048-0DC9-3A05-7639
    [[nodiscard]] bool mayEnter() const override { return open; }

    /// Whether the download may start.
    bool open{true};
};

/// A reboot that counts the times it was asked.
// uses-cert: stamp GOLD 7053-1B58-129A-45EF
class CountingReboot final : public usb::IDownloadReboot {
public:
    /// Counts the request; the real one does not come back.
    // uses-cert: stamp GOLD 472C-09B2-D079-89B3
    void enter() override { ++entered; }

    /// Times enter() was called.
    std::size_t entered{0};
};

/// The request over the two fakes.
// uses-cert: stamp GOLD 8B5E-EAFC-36B2-3F24
struct Rig {
    SetGate gate;
    CountingReboot reboot;
    usb::DownloadRequest request{gate, reboot};
};

}  // namespace

/// Nothing was asked yet.
// uses-cert: stamp GOLD 4DCD-C5CD-F518-AF70
TEST(DownloadRequest, StartsWithNone)
{
    Rig rig;
    EXPECT_EQ(rig.request.last(), DownloadOutcome::None);
}

/// The command download, with the gate open, enters the ROM download.
// uses-cert: stamp GOLD C72E-61C4-DCD9-EB44
TEST(DownloadRequest, DownloadEntersWhenTheGateIsOpen)
{
    Rig rig;
    rig.request.onCommand(LineCommand::Download);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::Entered);
    EXPECT_EQ(rig.reboot.entered, 1U);
    EXPECT_EQ(rig.request.last(), DownloadOutcome::Entered);
}

/// During an OTA or a write of the flash the download is refused, and the
/// radio does not restart.
// uses-cert: stamp GOLD FFC4-7E53-70E1-AE6E
TEST(DownloadRequest, DownloadIsRefusedWhileBusy)
{
    Rig rig;
    rig.gate.open = false;
    rig.request.onCommand(LineCommand::Download);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::RefusedBusy);
    EXPECT_EQ(rig.reboot.entered, 0U);
    EXPECT_EQ(rig.request.last(), DownloadOutcome::RefusedBusy);
}

/// The other commands never restart the radio and leave the last outcome.
// uses-cert: stamp GOLD D0BD-9688-0887-96FD
TEST(DownloadRequest, OtherCommandsDoNothing)
{
    Rig rig;
    rig.gate.open = false;
    rig.request.onCommand(LineCommand::Download);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::RefusedBusy);
    rig.gate.open = true;
    rig.request.onCommand(LineCommand::Hello);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::None);
    rig.request.onCommand(LineCommand::Unknown);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::None);
    EXPECT_EQ(rig.reboot.entered, 0U);
    EXPECT_EQ(rig.request.last(), DownloadOutcome::RefusedBusy);
}

/// The answer belongs to one call; the last outcome stays for the card.
// uses-cert: stamp GOLD F134-22C8-6A89-BA39
TEST(DownloadRequest, AnswerIsOnlyForTheCallThatAsked)
{
    Rig rig;
    rig.gate.open = false;
    rig.request.onCommand(LineCommand::Download);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::RefusedBusy);
    rig.request.onCommand(LineCommand::Hello);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::None);
    EXPECT_EQ(rig.request.last(), DownloadOutcome::RefusedBusy);
}

/// The reset of esptool on the lines asks the same as the command, gate
/// included.
// uses-cert: stamp GOLD 8BE9-E80C-42B0-3C4F
TEST(DownloadRequest, ResetOfEsptoolAsksTheGateToo)
{
    Rig rig;
    rig.gate.open = false;
    const auto start = core::Instant<core::ms>{core::Delay<core::ms>{0}};
    for (const usb::LineState lines : usb::kClassicResetSteps) {
        rig.request.onLineState(lines, start);
    }
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::RefusedBusy);
    rig.gate.open = true;
    for (const usb::LineState lines : usb::kClassicResetSteps) {
        rig.request.onLineState(lines, start);
    }
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::Entered);
    EXPECT_EQ(rig.reboot.entered, 1U);
}

/// A terminal that opens the port never restarts the radio.
// uses-cert: stamp GOLD 8560-93CE-BE7A-477D
TEST(DownloadRequest, OpeningThePortDoesNothing)
{
    Rig rig;
    const auto start = core::Instant<core::ms>{core::Delay<core::ms>{0}};
    rig.request.onLineState({true, true}, start);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::None);
    rig.request.onLineState({false, false}, start);
    EXPECT_EQ(rig.request.answer(), DownloadOutcome::None);
    EXPECT_EQ(rig.reboot.entered, 0U);
}
