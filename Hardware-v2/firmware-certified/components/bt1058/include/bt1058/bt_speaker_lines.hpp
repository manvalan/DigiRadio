// uses-cert: stamp-file GOLD DA13-FE0B-8986-293B
/// @file
/// The lines of the BT1058 about speakers, as values.
#pragma once

#include <optional>
#include <string>
#include <string_view>

#include "bt1058/bt_speaker_types.hpp"

namespace bt1058 {

/// The address of twelve hexadecimal digits, or nothing.
[[nodiscard]] std::optional<BtMac> parseBtMac(std::string_view text) noexcept;

/// The twelve upper case digits of an address.
[[nodiscard]] std::string btMacText(const BtMac& mac);

/// Reads the value of a +SCAN line: index, a field not used, address,
/// signal, length of the name and name. The name may hold the separator.
/// Nothing when the line is not such a line.
[[nodiscard]] std::optional<BtScanEntry> parseScanEntry(
    std::string_view text);

/// The line that connects the speaker.
[[nodiscard]] std::string connectLine(const BtMac& mac);

}  // namespace bt1058
