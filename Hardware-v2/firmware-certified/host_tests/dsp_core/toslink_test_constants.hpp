// uses-cert: stamp-file GOLD 8C21-BC02-6927-1500
/// @file
/// Register, words and log entries of the tests of the optical power. Values
/// only: no function lives here.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dsp::test {

/// SPDIF_TX_EN in the ADAU1452 data sheet.
constexpr std::uint16_t kTxEnableAddress = 0xF690;

/// The register on the wire, high byte first.
constexpr std::array<std::uint8_t, 2> kTxEnabledBytes{0x00, 0x01};
constexpr std::array<std::uint8_t, 2> kTxDisabledBytes{0x00, 0x00};

/// A value with a bit the register does not have, and a silent chip.
constexpr std::array<std::uint8_t, 2> kTxReservedBytes{0x00, 0x02};
constexpr std::array<std::uint8_t, 2> kTxSilentBytes{0xFF, 0xFF};

/// Entries of the fake register in the log.
constexpr const char* kLoggedTxRead = "txen.read";
constexpr const char* kLoggedTxOn = "txen.write on";
constexpr const char* kLoggedTxOff = "txen.write off";

/// Writes of a command whose readback never agrees.
constexpr std::size_t kTxAttempts = 2;

/// Bus writes of a mute of the optical output: two safeloads of one cell.
constexpr std::size_t kTxMuteWrites = 6;

/// Reasons to refuse a command.
constexpr std::size_t kTxRefusals = 4;

/// Ticks watched while nothing is to be written.
constexpr std::size_t kTxQuietTicks = 5;

}  // namespace dsp::test
