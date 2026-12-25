// uses-cert: stamp-file GOLD D8A4-CBB2-05D3-3EEF
/// @file
/// The transmitter enable of the optical output. Values only: no function
/// lives here.
#pragma once

#include <cstdint>

namespace dsp {

/// SPDIF_TX_EN, a control register. The v6 export does not list it: the
/// address is that of the ADAU1452 data sheet, register SPDIF_TX_EN, whose
/// bit 0 (TXEN) lets the S/PDIF transmitter send.
constexpr std::uint16_t kRegSpdifTxEn = 0xF690;

/// TXEN set and clear; the other bits of the register are reserved.
constexpr std::uint16_t kSpdifTxEnabled = 1;
constexpr std::uint16_t kSpdifTxDisabled = 0;

/// Writes of a command: the first and one retry.
constexpr std::uint32_t kSpdifTxAttempts = 2;

}  // namespace dsp
