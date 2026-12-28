// uses-cert: stamp-file GOLD 8488-EAF6-A61D-F083
/// @file
/// Limits and words of the USB on OTG. This file holds values only, so
/// that every number has one name.
#pragma once

#include <array>
#include <cstddef>
#include <string_view>

#include "core/quantity.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Longest command line the serial port holds, without its end. The
/// longest command, "download", takes eight.
constexpr std::size_t kMaxLineBytes = 32;

/// Ends a line (LF).
constexpr char kLineFeed = '\n';

/// Ends a line too (CR): screen, minicom and picocom send it alone.
constexpr char kCarriageReturn = '\r';

/// The command that asks who the radio is.
constexpr std::string_view kHelloWord = "hello";

/// The command that restarts into the ROM download.
constexpr std::string_view kDownloadWord = "download";

// A line cut at the limit is longer than any command: never read as one.
static_assert(kHelloWord.size() < kMaxLineBytes &&
                  kDownloadWord.size() < kMaxLineBytes,
              "a cut line must never spell a command");

/// ClassicReset of esptool as the host sends it, one change at a time
/// (esptool v5.1.0, esptool/reset.py, class ClassicReset, tag commit
/// 70afbaab): setDTR(False) and setRTS(True), chip in reset; after
/// enter_boot_delay (0.1 s) setDTR(True), then setRTS(False), chip out of
/// reset with IO0 low; after reset_delay (0.05 s, or 0.55 s on its later
/// attempts) setDTR(False). Repeated states, as the RTS writes repeat
/// the DTR one, are no change. A terminal that opens the port raises
/// both lines, or DTR only, never RTS alone first.
constexpr auto kClassicResetSteps = std::to_array<LineState>({
    {false, true},
    {true, true},
    {true, false},
    {false, false},
});

/// Longest time from the first step of the sequence to the last: 0.65 s
/// at the longest wait of esptool, plus the USB and the scheduling of
/// the host. A person toggling the lines from a terminal is slower.
constexpr core::Delay<core::ms> kResetSequenceLimit{1500};

}  // namespace usb
