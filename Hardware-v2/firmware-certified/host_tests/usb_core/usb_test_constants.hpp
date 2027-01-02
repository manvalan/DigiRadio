// uses-cert: stamp-file GOLD 7B20-F99A-A14A-6E19
/// @file
/// Numbers of the host tests of the USB. Values only.
#pragma once

#include <cstddef>
#include <cstdint>

namespace usb_test {

/// esptool waits this long with the chip in reset (EN low, IO0 high)
/// before it lets EN go: enter_boot_delay of ClassicReset, 0.1 s.
inline constexpr std::int64_t kEnterBootDelayMs = 100;

/// esptool waits this long with IO0 low after EN went high:
/// DEFAULT_RESET_DELAY, 0.05 s.
inline constexpr std::int64_t kResetDelayMs = 50;

/// The longer wait of the attempts after the first: DEFAULT_RESET_DELAY
/// plus 0.5 s.
inline constexpr std::int64_t kExtraResetDelayMs = 550;

/// A time well past the limit of the sequence.
inline constexpr std::int64_t kTooSlowMs = 5000;

/// The limit of the sequence as the plan fixes it (usb-otg.md, condition 2):
/// 1.5 s from the first step to the last, written out so a changed constant
/// fails.
inline constexpr std::int64_t kPlannedSequenceLimitMs = 1500;

/// A last step just past the planned limit: 1.6 s after the first.
inline constexpr std::int64_t kJustPastPlannedLimitMs = 1600;

/// When the terminal of a test closes the port, after it opened it.
inline constexpr std::int64_t kTerminalCloseMs = 300;

/// Times a test terminal opens and closes the port.
inline constexpr std::size_t kTerminalRounds = 4;

/// A command line with a byte of junk at its end.
inline constexpr char kJunkByte = 'x';

/// Bytes that end no line and hold no command: the bytes a terminal sends
/// for an arrow key.
inline constexpr char kArrowUp[] = "\x1b[A";

/// The longest value of the section "usb", measured: every word at its
/// longest and the chip v255.255.
inline constexpr std::size_t kLongestUsbValueBytes = 92;

/// The wait between the disconnect and the reset, in milliseconds: the
/// 1.5 s of lesson N6 d.
inline constexpr std::int64_t kDetachBeforeResetMs = 1500;

/// A version of the firmware, for the answer to "hello".
inline constexpr char kSomeVersion[] = "v0.14.6";

}  // namespace usb_test
