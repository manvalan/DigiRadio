// uses-cert: stamp-file GOLD 1B20-4E03-AC53-DFF5
/// @file
/// Host tests of the serial port: its answers, the reset of esptool, the
/// refusal during an OTA, and the answer to "hello".

#include <gtest/gtest.h>

#include <string>
#include <string_view>
#include <vector>

#include "usb/deferred_download.hpp"
#include "usb/serial_session.hpp"
#include "usb/usb_constants.hpp"
#include "usb/usb_words.hpp"
#include "usb_fakes.hpp"
#include "usb_test_constants.hpp"

using usb::DownloadOutcome;
using usb::LineState;
using Lines = std::vector<std::string>;

namespace {

/// The answer to "hello" of the tests.
constexpr std::string_view kHello = R"({"radio":"DigiRadio"})";

/// The session over an open gate, a deferred download and a port.
// uses-cert: stamp GOLD 6FAD-851D-C662-CE4F
struct Rig {
    usb_test::OpenGate gate;
    usb::DeferredDownload download;
    usb_test::SerialLines out;
    usb::SerialSession session{{gate, download, out, kHello}};

    /// Sends the text as the host would.
    // uses-cert: stamp GOLD 0A15-64B5-DF58-79AD
    void send(std::string_view text) { session.receive(text); }
};

/// An instant of the tests, in milliseconds since the start.
// uses-cert: stamp GOLD CD07-89CD-E2BA-40AE
core::Instant<core::ms> at(std::int64_t ms)
{
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

/// esptool's ClassicReset, at its own pace from the instant 0.
// uses-cert: stamp GOLD 04BB-F346-1B21-38D5
void esptoolReset(usb::SerialSession& session)
{
    std::int64_t when = 0;
    for (const LineState& step : usb::kClassicResetSteps) {
        session.lines(step, at(when));
        when += usb_test::kResetDelayMs;
    }
}

}  // namespace

/// "hello" is answered with its line.
// uses-cert: stamp GOLD D1B4-6F5C-E2D2-888D
TEST(SerialSession, AnswersHello)
{
    Rig rig;
    rig.send("hello\n");
    EXPECT_EQ(rig.out.written, (Lines{std::string{kHello}}));
}

/// "download" answers "ok download" and asks for the download; the
/// restart itself comes later, from the USB task.
// uses-cert: stamp GOLD CDAA-91F3-7E5B-5AC2
TEST(SerialSession, DownloadIsAnsweredThenAsked)
{
    Rig rig;
    rig.send("download\r");
    EXPECT_EQ(rig.out.written, (Lines{std::string{usb::kDownloadAnswer}}));
    EXPECT_TRUE(rig.download.due());
    EXPECT_EQ(rig.session.lastDownload(), DownloadOutcome::Entered);
}

/// During an OTA or a write of the flash the download is refused.
// uses-cert: stamp GOLD 465D-CBEC-A1FE-11B2
TEST(SerialSession, DownloadIsRefusedWhileBusy)
{
    Rig rig;
    rig.gate.open = false;
    rig.send("download\n");
    EXPECT_EQ(rig.out.written, (Lines{std::string{usb::kBusyAnswer}}));
    EXPECT_FALSE(rig.download.due());
    EXPECT_EQ(rig.session.lastDownload(), DownloadOutcome::RefusedBusy);
}

/// Any other line is "unknown"; an empty line has no answer.
// uses-cert: stamp GOLD C236-A595-C003-716E
TEST(SerialSession, OtherLinesAreUnknown)
{
    Rig rig;
    rig.send("reboot\n\nHELLO\n");
    EXPECT_EQ(rig.out.written, (Lines{std::string{usb::kUnknownAnswer},
                                      std::string{usb::kUnknownAnswer}}));
    EXPECT_FALSE(rig.download.due());
}

/// Lines split over several packets, and several lines in one.
// uses-cert: stamp GOLD 46E7-60A1-1607-28D1
TEST(SerialSession, LinesCrossThePackets)
{
    Rig rig;
    rig.send("hel");
    EXPECT_TRUE(rig.out.written.empty());
    rig.send("lo\nhello\n");
    EXPECT_EQ(rig.out.written,
              (Lines{std::string{kHello}, std::string{kHello}}));
}

/// The reset of esptool asks for the download, with no answer.
// uses-cert: stamp GOLD 1D98-46A9-63BF-B9E1
TEST(SerialSession, EsptoolResetAsksForTheDownload)
{
    Rig rig;
    esptoolReset(rig.session);
    EXPECT_TRUE(rig.download.due());
    EXPECT_TRUE(rig.out.written.empty());
    EXPECT_EQ(rig.session.lastDownload(), DownloadOutcome::Entered);
}

/// A terminal that opens and closes the port never asks.
// uses-cert: stamp GOLD 086C-1265-25E3-0E8D
TEST(SerialSession, TerminalNeverAsks)
{
    Rig rig;
    for (std::size_t round = 0; round < usb_test::kTerminalRounds; ++round) {
        rig.session.lines({true, true}, at(0));
        rig.session.lines({false, false}, at(usb_test::kTerminalCloseMs));
    }
    EXPECT_FALSE(rig.download.due());
    EXPECT_EQ(rig.session.lastDownload(), DownloadOutcome::None);
}

/// The reset of esptool during an OTA is refused too.
// uses-cert: stamp GOLD 5A7D-59CD-5DEB-84EA
TEST(SerialSession, EsptoolResetIsRefusedWhileBusy)
{
    Rig rig;
    rig.gate.open = false;
    esptoolReset(rig.session);
    EXPECT_FALSE(rig.download.due());
    EXPECT_EQ(rig.session.lastDownload(), DownloadOutcome::RefusedBusy);
}

/// The answer to "hello": the radio, the version and the chip.
// uses-cert: stamp GOLD AFF7-A4EB-3BBA-990D
TEST(SerialSession, HelloNamesRadioVersionAndChip)
{
    EXPECT_EQ(usb::helloOf(usb_test::kSomeVersion, {0, 1}),
              R"({"radio":"DigiRadio","version":"v0.14.6","chip":"v0.1"})");
}
