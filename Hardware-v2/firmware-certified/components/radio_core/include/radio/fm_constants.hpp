// uses-cert: stamp-file GOLD CAD1-0458-578A-E4B7
/// @file
/// Numbers of the FM side of the Si4684 (Silicon Labs AN649).
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// Lowest and highest frequency of the FM band, in kHz.
constexpr std::int32_t kFmBandBottomKhz = 87500;
constexpr std::int32_t kFmBandTopKhz = 108000;

/// Spacing of the channels, in kHz: 50, because Italian stations sit on
/// half channels such as 101.55 MHz. Both band limits are on this grid.
constexpr std::int32_t kFmStepKhz = 50;

/// Width of one round of a seek that wraps, in kHz: from a channel back to
/// it, the top and the bottom of the band one step apart.
constexpr std::int32_t kFmBandRoundKhz =
    kFmBandTopKhz - kFmBandBottomKhz + kFmStepKhz;

/// The weakest valid station, in dBuV and dB: the chip defaults of
/// FM_VALID_RSSI_THRESHOLD (17 dBuV, AN649 p. 87) and
/// FM_VALID_SNR_THRESHOLD (10 dB, p. 88). The seek stops only above both,
/// and the FM scan list keeps only such stations, so that both say the
/// same. To be set again after the measure on board 1 (v0.14.3, chap. 10).
constexpr std::int8_t kFmSeekRssiDbuv = 17;
constexpr std::int8_t kFmSeekSnrDb = 10;

/// Unit of the frequency fields of the chip, in kHz.
constexpr std::int32_t kFmChipUnitKhz = 10;

/// Opcode of FM_TUNE_FREQ.
constexpr std::uint8_t kOpFmTuneFreq = 0x30;

/// PROG_ID of FM_TUNE_FREQ: no HD program selected.
constexpr std::uint8_t kFmProgramId = 0;

/// Opcode of FM_RSQ_STATUS.
constexpr std::uint8_t kOpFmRsqStatus = 0x32;

/// ARG1 bit of FM_RSQ_STATUS that clears the latched STC interrupt.
constexpr std::uint8_t kFmRsqStcAckBit = 0x01;

/// Places of the FM_RSQ_STATUS fields in the reply payload, which starts at
/// RESP4: RESP5 flags, RESP6-7 READFREQ, RESP8 FREQOFF, RESP9 RSSI, RESP10
/// SNR, RESP11 MULT.
constexpr std::size_t kFmRsqFlagsAt = 1;
constexpr std::size_t kFmRsqFreqLowAt = 2;
constexpr std::size_t kFmRsqFreqHighAt = 3;
constexpr std::size_t kFmRsqFreqOffAt = 4;
constexpr std::size_t kFmRsqRssiAt = 5;
constexpr std::size_t kFmRsqSnrAt = 6;
constexpr std::size_t kFmRsqMultipathAt = 7;

/// Shortest FM_RSQ_STATUS payload that can be read: up to SNR.
constexpr std::size_t kFmRsqMinPayload = 7;

/// Flag bits of RESP5.
constexpr std::uint8_t kFmRsqValidBit = 0x01;
constexpr std::uint8_t kFmRsqAfcRailBit = 0x02;

/// Unit of FREQOFF, in ppm.
constexpr int kFmFreqOffPpm = 2;

/// Opcode of FM_SEEK_START.
constexpr std::uint8_t kOpFmSeekStart = 0x31;

/// ARG2 bits of FM_SEEK_START: SEEKUP and WRAP.
constexpr std::uint8_t kFmSeekUpBit = 0x02;
constexpr std::uint8_t kFmSeekWrapBit = 0x01;

/// ARG1 bit of FM_RSQ_STATUS that aborts a seek (CANCEL).
constexpr std::uint8_t kFmRsqCancelBit = 0x02;

/// Flag bit of RESP5 that says a seek hit the band limit (BLTF).
constexpr std::uint8_t kFmRsqBandLimitBit = 0x80;

/// STATUS0 bit that says a tune or seek is complete (STCINT).
constexpr std::uint8_t kStatusStcInt = 0x01;

}  // namespace radio
