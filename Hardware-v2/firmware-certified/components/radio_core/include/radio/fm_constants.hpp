// uses-cert: stamp-file GOLD 063A-5F06-1C73-08C4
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

/// Opcode of FM_ACF_STATUS (AN649 Rev. 2.0 pp. 33-35). ARG1 stays 0: its
/// D0 (ACFACK) would clear the ACF interrupts, which the reading leaves.
constexpr std::uint8_t kOpFmAcfStatus = 0x33;

/// Places of the FM_ACF_STATUS fields in the reply payload, which starts
/// at RESP4: RESP5 CONV and STATE flags, RESP6 ATTN, RESP7 HIGHCUT, RESP8
/// PILOT and STBLEND. RESP9 and RESP10 are reserved.
constexpr std::size_t kFmAcfFlagsAt = 1;
constexpr std::size_t kFmAcfAttenuationAt = 2;
constexpr std::size_t kFmAcfHighCutAt = 3;
constexpr std::size_t kFmAcfStereoAt = 4;

/// Shortest FM_ACF_STATUS payload that can be read: up to STBLEND.
constexpr std::size_t kFmAcfMinPayload = 5;

/// Bytes of the whole payload, RESP4 to RESP10.
constexpr std::size_t kFmAcfPayloadBytes = 7;

/// RESP5: the CONV flags (D6-D4) say the function has reached its
/// target, the STATE flags (D2-D0) that it acts. Each function keeps the
/// place it has among the interrupts of RESP4 (blend D2, high cut D1,
/// soft mute D0), three places higher for CONV.
constexpr std::uint8_t kFmAcfBlendConvBit = 0x40;
constexpr std::uint8_t kFmAcfHighCutConvBit = 0x20;
constexpr std::uint8_t kFmAcfSoftMuteConvBit = 0x10;
constexpr std::uint8_t kFmAcfBlendStateBit = 0x04;
constexpr std::uint8_t kFmAcfHighCutStateBit = 0x02;
constexpr std::uint8_t kFmAcfSoftMuteStateBit = 0x01;

/// RESP6 D4:0: ATTN, the soft mute attenuation in dB (0 to 31).
constexpr std::uint8_t kFmAcfAttenuationMask = 0x1F;

/// RESP7: HIGHCUT in 100 Hz steps (kHighCutStep), 10 to 200, that is
/// 1 kHz to 20 kHz.
constexpr std::uint8_t kFmAcfHighCutMinSteps = 10;
constexpr std::uint8_t kFmAcfHighCutMaxSteps = 200;

/// RESP8: D7 PILOT, D6:0 STBLEND in percent (0 to 100).
constexpr std::uint8_t kFmAcfPilotBit = 0x80;
constexpr std::uint8_t kFmAcfSeparationMask = 0x7F;
constexpr std::uint8_t kFmAcfSeparationMax = 100;

}  // namespace radio
