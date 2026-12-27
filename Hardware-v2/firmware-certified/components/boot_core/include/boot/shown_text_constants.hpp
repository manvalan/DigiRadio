// uses-cert: stamp-file GOLD 3814-88E0-7949-7055
/// @file
/// What a text told by a module may hold once it is shown.
#pragma once

#include <cstddef>

namespace boot {

/// The first and the last character shown as they are: printable ASCII.
constexpr char kShownFirst = ' ';
constexpr char kShownLast = '~';

/// The two printable characters JSON would double, shown as the stand-in
/// so that a shown text is never longer once written.
constexpr char kShownQuote = '"';
constexpr char kShownBackslash = '\\';

/// What every other character becomes.
constexpr char kShownStandIn = '?';

/// The most characters kept of the version the Bluetooth module told.
constexpr std::size_t kBtShownFirmwareMax = 48;

/// The most characters kept of the PROFILE value from before its write.
constexpr std::size_t kBtShownProfileMax = 16;

}  // namespace boot
