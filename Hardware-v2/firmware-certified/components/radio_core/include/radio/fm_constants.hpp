// uses-cert: stamp-file GOLD 989F-48AF-EB7D-A37C
/// @file
/// Numbers of the FM side of the Si4684 (Silicon Labs AN649).
#pragma once

#include <cstdint>

namespace radio {

/// Lowest and highest frequency of the FM band, in kHz.
constexpr std::uint32_t kFmBandBottomKhz = 87500;
constexpr std::uint32_t kFmBandTopKhz = 108000;

/// Spacing of the channels, in kHz. Both band limits are on this grid.
constexpr std::uint32_t kFmStepKhz = 100;

/// Unit of the frequency fields of the chip, in kHz.
constexpr std::uint32_t kFmChipUnitKhz = 10;

/// Opcode of FM_TUNE_FREQ.
constexpr std::uint8_t kOpFmTuneFreq = 0x30;

/// ANTCAP value that lets the chip choose the antenna capacitor.
constexpr std::uint16_t kFmAntCapAuto = 0;

/// PROG_ID of FM_TUNE_FREQ: no HD program selected.
constexpr std::uint8_t kFmProgramId = 0;

/// Opcode of FM_RSQ_STATUS.
constexpr std::uint8_t kOpFmRsqStatus = 0x32;

/// ARG1 bit of FM_RSQ_STATUS that clears the latched STC interrupt.
constexpr std::uint8_t kFmRsqStcAckBit = 0x01;

}  // namespace radio
