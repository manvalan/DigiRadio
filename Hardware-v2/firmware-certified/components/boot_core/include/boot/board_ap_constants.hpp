// uses-cert: stamp-file GOLD 7AEC-85DC-ADE7-7CCE
/// @file
/// Limits of the passphrase of the access point of the board.
#pragma once

#include <cstddef>

#include "boot/wifi_constants.hpp"

namespace boot {

/// Shortest passphrase of the board: the one of the maintenance password,
/// which is the same text.
constexpr std::size_t kBoardApPassphraseMinBytes = 12;

/// Longest passphrase of the board: the WPA2 limit.
constexpr std::size_t kBoardApPassphraseMaxBytes = kWifiPassphraseMaxBytes;

/// First printable ASCII byte accepted in the passphrase (space).
constexpr unsigned char kBoardApFirstByte = 0x20;

/// Last printable ASCII byte accepted in the passphrase (tilde).
constexpr unsigned char kBoardApLastByte = 0x7E;

}  // namespace boot
