// uses-cert: stamp-file GOLD 008D-2AAE-4472-7776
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

/// POWER_ENABLE1 in the ADAU1452 data sheet, p. 118, and its TX_PWR bit.
constexpr std::uint16_t kTxPowerAddress = 0xF051;
constexpr std::uint16_t kTxPowerBit = 0x0004;

/// POWER_ENABLE1 on the wire: every bit but TX_PWR, every bit, TX_PWR alone
/// (what each download writes), and a bit the register does not have.
constexpr std::array<std::uint8_t, 2> kPowerOthersBytes{0x00, 0x1B};
constexpr std::array<std::uint8_t, 2> kPowerAllBytes{0x00, 0x1F};
constexpr std::array<std::uint8_t, 2> kPowerTxOnlyBytes{0x00, 0x04};
constexpr std::array<std::uint8_t, 2> kPowerReservedBytes{0x00, 0x20};

/// Entries of the fake power register in the log.
constexpr const char* kLoggedPwrRead = "txpwr.read";
constexpr const char* kLoggedPwrOn = "txpwr.write on";
constexpr const char* kLoggedPwrOff = "txpwr.write off";

/// Writes of a command whose readback never agrees.
constexpr std::size_t kTxAttempts = 2;

/// Bus writes of a mute of the optical output: two safeloads of one cell.
constexpr std::size_t kTxMuteWrites = 6;

/// Reasons to refuse a command.
constexpr std::size_t kTxRefusals = 4;

/// Ticks watched while nothing is to be written.
constexpr std::size_t kTxQuietTicks = 5;

}  // namespace dsp::test
