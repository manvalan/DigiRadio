// uses-cert: stamp-file GOLD 3316-7EA6-8C32-70CB
/// @file
/// Values that the SPI NOR flash tests use. This file holds values only.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "storage/jedec_id.hpp"

namespace storage_test {

/// Parts that U3 may carry.
inline constexpr std::array<storage::FlashPart, 2> kU3Parts{
    storage::FlashPart::Gd25q128, storage::FlashPart::W25q128jv};
/// Part that U7 may carry.
inline constexpr std::array<storage::FlashPart, 1> kU7Parts{
    storage::FlashPart::W25q16jw};
/// A list that wrongly names the absent part.
inline constexpr std::array<storage::FlashPart, 2> kSloppyParts{
    storage::FlashPart::Absent, storage::FlashPart::Unknown};

/// A reply to Read Identification: what comes in while the command goes
/// out, then the three ID bytes.
inline constexpr std::array<std::uint8_t, 4> kPositionedReply{0x11, 0xC8,
                                                              0x40, 0x18};
/// The ID that kPositionedReply holds.
inline constexpr storage::JedecId kPositionedId{0xC8, 0x40, 0x18};

/// Frames of a wake, a settle of an idle part and an identify.
inline constexpr std::size_t kLookFrames = 3;
/// Status reads of the settle that meets an erase of two busy reports.
inline constexpr std::size_t kSettleReads = 3;

/// Bytes of the fake memory: three sectors.
inline constexpr std::size_t kFakeBytes = 12288;
/// Start of the second sector.
inline constexpr std::uint32_t kSectorAddress = 0x1000;
/// Inside a page of the second sector.
inline constexpr std::uint32_t kInPageAddress = 0x1204;
/// Four bytes before a page boundary.
inline constexpr std::uint32_t kPageTailAddress = 0x12FC;
/// Last byte of the second sector.
inline constexpr std::uint32_t kLastSectorByte = 0x1FFF;
/// Size of the parts on U3.
inline constexpr std::uint32_t kU3Bytes = 0x1000000;
/// Last byte of the parts on U3.
inline constexpr std::uint32_t kLastU3Address = 0xFFFFFF;
/// Longer than a page, so that a read needs two commands.
inline constexpr std::size_t kLongRead = 300;
/// One more than a page.
inline constexpr std::size_t kOverPage = 257;

/// Data to program.
inline constexpr std::array<std::uint8_t, 4> kPayload{0xA5, 0x5A, 0x0F, 0x3C};
/// Longer than the four bytes left in the page.
inline constexpr std::array<std::uint8_t, 5> kLongPayload{1, 1, 1, 1, 1};
/// Every bit of the low half.
inline constexpr std::uint8_t kLowNibble = 0x0F;
/// Every bit of the high half.
inline constexpr std::uint8_t kHighNibble = 0xF0;

/// Status reads that report WIP in the short busy test.
inline constexpr std::uint32_t kBusyPolls = 3;
/// More status reads than any timeout allows.
inline constexpr std::uint32_t kStuck = 100000;
/// A clock a few milliseconds before it wraps.
inline constexpr std::uint32_t kNearWrap = 0xFFFFFFFD;

/// Read Identification as sent on a full duplex bus.
inline constexpr std::array<std::uint8_t, 4> kIdFrame{0x9F, 0, 0, 0};
/// Status read as sent on a full duplex bus.
inline constexpr std::array<std::uint8_t, 2> kStatusFrame{0x05, 0};
/// Place of the first program or erase frame: after the identification,
/// write enable and status frames.
inline constexpr std::size_t kCommandFrame = 3;
/// Program of kPayload at kInPageAddress.
inline constexpr std::array<std::uint8_t, 8> kProgramFrame{
    0x02, 0x00, 0x12, 0x04, 0xA5, 0x5A, 0x0F, 0x3C};
/// Erase of the sector at kSectorAddress.
inline constexpr std::array<std::uint8_t, 4> kEraseFrame{0x20, 0x00, 0x10,
                                                         0x00};

}  // namespace storage_test
