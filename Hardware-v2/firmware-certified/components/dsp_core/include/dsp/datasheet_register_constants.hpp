// uses-cert: stamp-file GOLD FC5B-FE3C-631C-B113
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

}  // namespace dsp
