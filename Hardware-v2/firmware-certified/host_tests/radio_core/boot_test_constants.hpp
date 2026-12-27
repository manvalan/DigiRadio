// uses-cert: stamp-file GOLD ED27-65EB-CE90-B696
/// @file
/// Values that the boot host tests expect. Every image byte is synthetic.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace radio_test {

/// Opcodes of AN649 as the chip must see them.
constexpr std::uint8_t kSeenPowerUp = 0x01;
constexpr std::uint8_t kSeenHostLoad = 0x04;
constexpr std::uint8_t kSeenLoadInit = 0x06;
constexpr std::uint8_t kSeenBoot = 0x07;
constexpr std::uint8_t kSeenPartInfo = 0x08;
constexpr std::uint8_t kSeenSysState = 0x09;
constexpr std::uint8_t kSeenSetProperty = 0x13;

/// Place of IBIAS_RUN (ARG13) in the bytes of POWER_UP.
constexpr std::size_t kPowerUpRunBiasAt = 13;

/// Properties the plan sends for FM and for DAB.
constexpr std::size_t kFmProperties = 20;
constexpr std::size_t kDabProperties = 23;

/// Waits of the legacy sequence.
constexpr std::uint32_t kSeenResetLowMs = 5;
constexpr std::uint32_t kSeenResetSettleMs = 20;
constexpr std::uint32_t kSeenPowerUpSettleMs = 20;
constexpr std::uint32_t kSeenPatchSettleMs = 4;

/// Sizes of the synthetic images.
constexpr std::size_t kPatchSize = 3;
constexpr std::size_t kFmSize = 5;
constexpr std::size_t kDabSize = 6;

/// Largest host load payload, the header before it and an image that needs
/// three host loads.
constexpr std::size_t kChunk = 2044;
constexpr std::size_t kLoadHeader = 4;
constexpr std::size_t kThreeChunkSize = 4089;
constexpr std::array<std::size_t, 3> kThreeChunkTransfers = {2048, 2048, 2048};

/// Bytes of one patch piece, and of its transfer with the header.
constexpr std::size_t kPatchPiece = 124;
constexpr std::size_t kPatchTransfer = 128;

/// A patch and an application image one byte past a whole number of pieces.
constexpr std::size_t kOddPatchSize = 249;
constexpr std::size_t kOddImageSize = 2045;

/// Step of the pattern that fills an image.
constexpr std::size_t kByteStep = 7;

/// Command error flag and clear-to-send as STATUS0, and the mute byte.
constexpr std::uint8_t kChipReady = 0x80;
constexpr std::uint8_t kChipRefuses = 0xC0;
constexpr std::uint8_t kChipBusy = 0x00;
constexpr std::uint8_t kChipDead = 0xFF;

/// IMAGE values of GET_SYS_STATE.
constexpr std::uint8_t kRunsBootloader = 0;
constexpr std::uint8_t kRunsFm = 1;
constexpr std::uint8_t kRunsDab = 2;

/// Position of the IMAGE byte and of the part number in a raw reply.
constexpr std::size_t kRawImageAt = 5;
constexpr std::size_t kRawRevisionAt = 5;
constexpr std::size_t kRawRomIdAt = 6;
constexpr std::size_t kRawPartLowAt = 9;
constexpr std::size_t kRawPartHighAt = 10;

/// Part information the fake chip reports: a Si4684.
constexpr std::uint8_t kChipRevision = 9;
constexpr std::uint8_t kRomId = 16;
constexpr std::uint8_t kPartLow = 0x4C;
constexpr std::uint8_t kPartHigh = 0x12;
constexpr std::uint16_t kPartNumber = 0x124C;

/// Duration of the slow boot of the real chip.
constexpr std::uint32_t kSlowBootMs = 260;

/// Time a test makes every transfer take, to pass the boot limit.
constexpr std::uint32_t kSlowTransferMs = 700;

/// Crystal data the boot tests pass in.
constexpr std::uint8_t kBootIbias = 72;
constexpr std::int32_t kBootXtalHz = 19200000;
constexpr std::uint8_t kBootCtun = 5;

/// POWER_UP that those values make (AN649).
constexpr std::array<std::uint8_t, 16> kBootPowerUpBytes = {
    0x01, 0x00, 0x17, 72, 0x00, 0xF8, 0x24, 0x01,
    5,    0x10, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00};

/// POWER_UP of the calibrated values of the record tests.
constexpr std::array<std::uint8_t, 16> kRecalibratedBytes = {
    0x01, 0x00, 0x17, 80, 0x06, 0xF7, 0x24, 0x01,
    3,    0x10, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00};

}  // namespace radio_test
