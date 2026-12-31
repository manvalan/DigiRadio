// uses-cert: stamp-file GOLD 8557-1FCB-E561-DCDC
/// @file
/// Host tests of the recognition of the reset of esptool on DTR and RTS,
/// and of the terminals that must never trigger it (condition 2 of the
/// Architetto, usb-otg.md).

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "usb/reset_signals.hpp"
#include "usb/usb_constants.hpp"
#include "usb_test_constants.hpp"

using usb::LineState;
using usb_test::kEnterBootDelayMs;
using usb_test::kExtraResetDelayMs;
using usb_test::kResetDelayMs;

namespace {

/// One SET_CONTROL_LINE_STATE of the host, at a time from the start.
// uses-cert: stamp GOLD 7E97-85AC-0EA9-74EA
struct Request {
    LineState lines;
    std::int64_t atMs;
};

/// Both lines low (IO0 high, EN high on an auto-reset circuit).
constexpr LineState kNone{false, false};
/// RTS only (EN low: chip in reset, IO0 high).
constexpr LineState kRtsOnly{false, true};
/// DTR only (IO0 low, EN high).
constexpr LineState kDtrOnly{true, false};
/// Both lines high, as a terminal opens the port.
constexpr LineState kBoth{true, true};

/// The instant this far from the start.
// uses-cert: stamp GOLD BEA8-4048-85BF-479E
core::Instant<core::ms> at(std::int64_t ms)
{
    return core::Instant<core::ms>{core::Delay<core::ms>{ms}};
}

/// How many times the requests, in order, give the download.
// uses-cert: stamp GOLD CDE4-0E90-6475-FAF0
std::size_t downloadsOf(usb::ResetSignals& signals,
                        std::span<const Request> requests)
{
    std::size_t count = 0;
    for (const Request& request : requests) {
        signals.observe(request.lines, at(request.atMs));
        if (signals.completed()) {
            ++count;
        }
    }
    return count;
}

/// ClassicReset of esptool after a port opened with both lines high, as
/// pyserial opens it, with the given wait after EN goes high. Each RTS
/// write repeats the DTR write (the usbser.sys work-around), so the host
/// sends the same state twice.
// uses-cert: stamp GOLD 6FCD-4AF6-7B59-9513
std::vector<Request> classicReset(std::int64_t startMs,
                                  std::int64_t resetDelayMs)
{
    const std::int64_t released = startMs + kEnterBootDelayMs;
    return {{kRtsOnly, startMs},   {kRtsOnly, startMs},
            {kRtsOnly, startMs},   {kBoth, released},
            {kDtrOnly, released},  {kDtrOnly, released},
            {kNone, released + resetDelayMs}};
}

/// UnixTightReset of esptool: both lines set together at each step.
// uses-cert: stamp GOLD BD3A-0EF3-8FA1-B71D
std::vector<Request> unixTightReset(std::int64_t startMs)
{
    const std::int64_t released = startMs + kEnterBootDelayMs;
    return {{kNone, startMs},     {kBoth, startMs},
            {kRtsOnly, startMs},  {kDtrOnly, released},
            {kNone, released + kResetDelayMs},
            {kNone, released + kResetDelayMs}};
}

/// The requests of one terminal that opens the port and closes it.
// uses-cert: stamp GOLD 8B74-D1DF-8479-BA21
std::vector<Request> openAndClose(LineState opened)
{
    return {{opened, 0}, {kNone, usb_test::kTerminalCloseMs}};
}

}  // namespace

/// ClassicReset of esptool, with the first wait.
// uses-cert: stamp GOLD 3C23-0EC5-EDE9-8F23
TEST(ResetSignals, RecognizesClassicReset)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals, classicReset(0, kResetDelayMs)), 1U);
}

/// ClassicReset of esptool, with the longer wait of its later attempts.
// uses-cert: stamp GOLD 3A56-85E3-55B5-5149
TEST(ResetSignals, RecognizesClassicResetWithTheExtraDelay)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals, classicReset(0, kExtraResetDelayMs)),
              1U);
}

/// The same sequence, too slow: someone toggling the lines by hand.
// uses-cert: stamp GOLD 6C38-AC27-7FC8-FE15
TEST(ResetSignals, RefusesASequenceSlowerThanTheLimit)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals,
                          classicReset(0, usb_test::kTooSlowMs)), 0U);
    const auto limit = usb::kResetSequenceLimit.value();
    const auto late = classicReset(0, limit - kEnterBootDelayMs + 1);
    EXPECT_EQ(downloadsOf(signals, late), 0U);
}

/// The last step exactly at the limit still counts.
// uses-cert: stamp GOLD EAE9-1A27-D97D-84B3
TEST(ResetSignals, TakesTheLastStepAtTheLimit)
{
    usb::ResetSignals signals;
    const auto limit = usb::kResetSequenceLimit.value();
    EXPECT_EQ(downloadsOf(signals,
                          classicReset(0, limit - kEnterBootDelayMs)), 1U);
}

/// The limit is the one of the plan, 1.5 s, and not only "the constant":
/// a ClassicReset whose last step comes at 1.6 s is refused.
// uses-cert: stamp GOLD 2DB5-3AC3-DCD0-5D6F
TEST(ResetSignals, LimitIsTheOneAndAHalfSecondsOfThePlan)
{
    EXPECT_EQ(usb::kResetSequenceLimit.value(),
              usb_test::kPlannedSequenceLimitMs);
    usb::ResetSignals signals;
    const auto late = classicReset(
        0, usb_test::kJustPastPlannedLimitMs - kEnterBootDelayMs);
    EXPECT_EQ(downloadsOf(signals, late), 0U);
}

/// esptool on Linux and macOS tries UnixTightReset first: that one is not
/// recognized, the ClassicReset of its next attempt is.
// uses-cert: stamp GOLD EF9D-861A-62F5-BB6E
TEST(ResetSignals, RecognizesOnlyTheClassicAttemptOfEsptool)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals, unixTightReset(0)), 0U);
    EXPECT_EQ(downloadsOf(signals,
                          classicReset(usb_test::kTooSlowMs, kResetDelayMs)),
              1U);
}

/// A sequence broken by another state starts again from its first step.
// uses-cert: stamp GOLD 8C06-47AF-307E-5E40
TEST(ResetSignals, BrokenSequenceStartsAgain)
{
    usb::ResetSignals signals;
    const std::vector<Request> broken{
        {kRtsOnly, 0}, {kBoth, 0}, {kNone, 0},
        {kDtrOnly, 0}, {kNone, 0}};
    EXPECT_EQ(downloadsOf(signals, broken), 0U);
    EXPECT_EQ(downloadsOf(signals, classicReset(0, kResetDelayMs)), 1U);
}

/// After a download the sequence must come whole again.
// uses-cert: stamp GOLD B527-5E4A-6694-FB01
TEST(ResetSignals, ForgetsTheSequenceAfterADownload)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals, classicReset(0, kResetDelayMs)), 1U);
    const std::vector<Request> tail{
        {kBoth, 0}, {kDtrOnly, 0}, {kNone, 0}};
    EXPECT_EQ(downloadsOf(signals, tail), 0U);
}

/// The host repeats the last state (UnixTightReset writes DTR low once
/// more): that is no second download.
// uses-cert: stamp GOLD F76A-EE3D-2EE4-173C
TEST(ResetSignals, RepeatedLastStateIsNoSecondDownload)
{
    usb::ResetSignals signals;
    auto requests = classicReset(0, kResetDelayMs);
    requests.push_back(requests.back());
    EXPECT_EQ(downloadsOf(signals, requests), 1U);
}

/// screen, minicom, picocom and pyserial by default raise both lines when
/// they open the port and drop them when they close it.
// uses-cert: stamp GOLD 402E-A3BE-E469-ABED
TEST(ResetSignals, TerminalWithBothLinesNeverTriggers)
{
    usb::ResetSignals signals;
    for (std::size_t round = 0; round < usb_test::kTerminalRounds;
         ++round) {
        EXPECT_EQ(downloadsOf(signals, openAndClose(kBoth)), 0U);
    }
}

/// A terminal that raises DTR only (picocom --lower-rts, a pyserial
/// script with rts=False), or RTS only.
// uses-cert: stamp GOLD FB50-8F20-8B45-44FB
TEST(ResetSignals, TerminalWithOneLineNeverTriggers)
{
    usb::ResetSignals signals;
    EXPECT_EQ(downloadsOf(signals, openAndClose(kDtrOnly)), 0U);
    EXPECT_EQ(downloadsOf(signals, openAndClose(kRtsOnly)), 0U);
}

/// Terminals that write one line at a time: DTR then RTS on open, and on
/// close DTR first or RTS first.
// uses-cert: stamp GOLD 4827-CE52-4BAB-4499
TEST(ResetSignals, TerminalWritingOneLineAtATimeNeverTriggers)
{
    usb::ResetSignals signals;
    const std::vector<Request> dtrFirst{
        {kDtrOnly, 0}, {kBoth, 0}, {kRtsOnly, 0}, {kNone, 0}};
    EXPECT_EQ(downloadsOf(signals, dtrFirst), 0U);
    const std::vector<Request> rtsFirst{
        {kRtsOnly, 0}, {kBoth, 0}, {kDtrOnly, 0}, {kBoth, 0}};
    EXPECT_EQ(downloadsOf(signals, rtsFirst), 0U);
}
