// uses-cert: stamp-file GOLD C8D9-28B3-EA4E-6125
/// @file
/// Registers of the ADAU1452 that the SigmaStudio export does not list, taken
/// from the data sheet by hand: the only exception to "addresses come from
/// the generator". Values only: no function lives here.
#pragma once

#include <cstdint>

namespace dsp {

/// SPDIF_TX_EN, a 16 bit control register, 0x0000 after reset: ADAU1452 data
/// sheet Rev. D, p. 43 and p. 167 Table 146. Absent from the v6 export.
constexpr std::uint16_t kRegSpdifTxEn = 0xF690;

/// Bit 0 (TXEN) set, the S/PDIF transmitter sends; clear, it sends zeros.
/// The other bits of the register are not described.
constexpr std::uint16_t kSpdifTxEnabled = 1;
constexpr std::uint16_t kSpdifTxDisabled = 0;

/// POWER_ENABLE1, a 16 bit control register, 0x0000 after reset: ADAU1452
/// data sheet Rev. D, p. 118. Every download of the program writes it with
/// the transmitter powered.
constexpr std::uint16_t kRegSpdifTxPower = 0xF051;

/// Bit 2 (TX_PWR) set, the S/PDIF transmitter is powered; clear, its pin is
/// held low, so the TOSLINK LED is dark. Only this bit is ours.
constexpr std::uint16_t kSpdifTxPowerBit = 0x0004;

/// The bits the register has: PDM1, PDM0, TX, RX and ADC power (bits 4..0).
/// A word with another bit set is not a real read.
constexpr std::uint16_t kPowerEnable1Bits = 0x001F;

}  // namespace dsp
