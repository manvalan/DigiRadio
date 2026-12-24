// uses-cert: stamp-file GOLD EC54-9133-5505-A06A
/// @file
/// Numbers of the RDS element. Nothing else in it holds a number.
#pragma once

#include <cstddef>
#include <cstdint>

#include "core/quantity.hpp"
#include "radio/radio_constants.hpp"
#include "radio/rds_types.hpp"

namespace radio {

/// Characters of a programme service name (IEC 62106).
inline constexpr std::size_t kPsCharacters = 8;

/// Most characters of a RadioText (IEC 62106).
inline constexpr std::size_t kRtCharacters = 64;

/// FM_RDS_STATUS (AN649 p.35-38).
inline constexpr std::uint8_t kOpFmRdsStatus = 0x34;

/// ARG1 of FM_RDS_STATUS: clear RDSINT. STATUSONLY and MTFIFO stay 0.
inline constexpr std::uint8_t kFmRdsIntAckBit = 0x01;

/// Places in the payload (RESP4 is 0): RESP5, RESP10, RESP11.
inline constexpr std::size_t kFmRdsFlagsAt = 1;
inline constexpr std::size_t kFmRdsUsedAt = 6;
inline constexpr std::size_t kFmRdsGroupAt = 7;

/// Bits of RESP5.
inline constexpr std::uint8_t kFmRdsLostBit = 0x01;
inline constexpr std::uint8_t kFmRdsSyncBit = 0x02;

/// Blocks of a group, A to D.
inline constexpr std::size_t kRdsBlocks = 4;

/// Bytes of the four blocks, low byte first.
inline constexpr std::size_t kRdsBlockBytes = 8;

/// RESP11 to RESP19: the error byte and the blocks.
inline constexpr std::size_t kRdsGroupBytes = 1 + kRdsBlockBytes;

/// Payload of a whole reply, up to RESP19.
inline constexpr std::size_t kFmRdsPayload = kFmRdsGroupAt + kRdsGroupBytes;

/// Groups the chip FIFO holds (datasheet p.21): the most read in one turn.
inline constexpr std::size_t kRdsDrainLimit = 25;

/// Bits of a byte and of one BLE field.
inline constexpr unsigned kRdsByteBits = 8;
inline constexpr unsigned kRdsBleBits = 2;

/// Mask of one BLE field; BLE 1 is corrected, 2 and 3 are refused.
inline constexpr unsigned kRdsBleMask = 0x03;

/// Where the BLE of block A sits in the error byte.
inline constexpr unsigned kRdsBleTopShift = 6;

/// Where the group type and version sit in block B.
inline constexpr unsigned kRdsGroupCodeShift = 11;

}  // namespace radio

namespace radio {

/// Programme types, 0 to 31.
inline constexpr std::uint8_t kProgrammeTypes = 32;

/// Where PTY sits in block B (IEC 62106).
inline constexpr unsigned kRdsPtyShift = 5;
inline constexpr unsigned kRdsPtyMask = 0x1F;

}  // namespace radio

namespace radio {

/// Group types of the decoders.
inline constexpr std::uint8_t kRdsPsType = 0;
inline constexpr std::uint8_t kRdsRtType = 2;

/// PS segments of two characters and the mask of their address.
inline constexpr std::size_t kPsSegments = 4;
inline constexpr unsigned kPsSegmentMask = 0x03;

/// Characters below this are control codes; 0x7F is DEL.
inline constexpr std::byte kRdsFirstPrintable{0x20};
inline constexpr std::byte kRdsDelete{0x7F};

}  // namespace radio

namespace radio {

/// Segments of a RadioText and the mask of their address.
inline constexpr std::size_t kRtSegments = 16;
inline constexpr unsigned kRtSegmentMask = 0x0F;

/// The A/B flag in block B.
inline constexpr std::uint16_t kRtFlagMask = 0x10;

/// Characters of a segment: blocks C and D (2A), block D only (2B).
inline constexpr std::size_t kRtWidthA = 4;
inline constexpr std::size_t kRtWidthB = 2;

/// Carriage return: the end of a short text.
inline constexpr std::byte kRtEnd{0x0D};

}  // namespace radio

namespace radio {

/// Group 3A, the announcement of open data applications.
inline constexpr RdsGroupCode kRdsOdaGroup{6};

/// Application group of an ODA in block B of 3A; 0 and 31 carry none.
inline constexpr unsigned kOdaCarrierMask = 0x1F;

/// Application id of RadioText Plus.
inline constexpr std::uint16_t kRtPlusAid = 0x4BD7;

/// Item running in block B of an RT+ group, and the bits of the first tag.
inline constexpr std::uint16_t kRtPlusRunningBit = 0x08;
inline constexpr std::uint16_t kRtPlusHighMask = 0x07;

/// Bits of blocks C and D in the 35 bits of the two tags.
inline constexpr unsigned kRtPlusBlockCShift = 16;
inline constexpr unsigned kRtPlusBlockBShift = 32;

/// Places of content type, start and length marker of the two tags.
inline constexpr unsigned kRtPlusTypeShift1 = 29;
inline constexpr unsigned kRtPlusStartShift1 = 23;
inline constexpr unsigned kRtPlusLengthShift1 = 17;
inline constexpr unsigned kRtPlusTypeShift2 = 11;
inline constexpr unsigned kRtPlusStartShift2 = 5;
inline constexpr unsigned kRtPlusLengthShift2 = 0;

/// Masks: six bits, and the five of the second length.
inline constexpr unsigned kRtPlusSixBits = 0x3F;
inline constexpr unsigned kRtPlusFiveBits = 0x1F;

/// Content types of the title and of the artist.
inline constexpr std::uint8_t kRtPlusTitle = 1;
inline constexpr std::uint8_t kRtPlusArtist = 4;

/// Tags of an RT+ group.
inline constexpr std::size_t kRtPlusTagCount = 2;

}  // namespace radio

namespace radio {

/// Group 0A, the only one with alternative frequencies.
inline constexpr RdsGroupCode kRdsAfGroup{0};

/// AF codes (IEC 62106): 1 to 204 are 87.6 to 107.9 MHz; 250 says that an
/// LF/MF code follows.
inline constexpr std::uint8_t kAfFirstCode = 1;
inline constexpr std::uint8_t kAfLastCode = 204;
inline constexpr std::uint8_t kAfLowBandFollows = 250;
inline constexpr std::int32_t kAfBaseKhz = 87500;
inline constexpr std::int32_t kAfStepKhz = 100;

/// Frequencies the list holds (the most a 0A list announces).
inline constexpr std::size_t kAfCapacity = 25;

}  // namespace radio

namespace radio {

/// Group 4A, the clock time (IEC 62106).
inline constexpr RdsGroupCode kRdsClockGroup{8};

/// Bits of block B that are the top of the MJD, and where they go.
inline constexpr std::uint32_t kCtMjdHighMask = 0x03;
inline constexpr unsigned kCtMjdHighShift = 15;

/// Hour: one bit of block C above four of block D. Minute: block D.
inline constexpr unsigned kCtHourHighShift = 4;
inline constexpr unsigned kCtHourLowShift = 12;
inline constexpr unsigned kCtMinuteShift = 6;
inline constexpr unsigned kCtMinuteMask = 0x3F;

/// Limits of the fields.
inline constexpr unsigned kCtHours = 24;
inline constexpr unsigned kCtMinutes = 60;

/// MJD of 1970-01-01 and of the last day of 2099.
inline constexpr std::int64_t kCtMjdUnixOrigin = 40587;
inline constexpr std::int64_t kCtMjdLast = 88068;

/// Seconds of a day, an hour and a minute; milliseconds of a second.
inline constexpr std::int64_t kSecondsPerDay = 86400;
inline constexpr std::int64_t kSecondsPerHour = 3600;
inline constexpr std::int64_t kSecondsPerMinute = 60;
inline constexpr std::int64_t kMsPerSecond = 1000;

/// Most two clock times may disagree with the board clock between them.
inline constexpr core::Delay<core::ms> kCtCoherence{2000};

}  // namespace radio

namespace radio {

/// Bytes of a whole FM_RDS_STATUS reply.
inline constexpr std::size_t kFmRdsReplyBytes =
    kReplyLeadInBytes + kStatusBytes + kFmRdsPayload;

}  // namespace radio

namespace radio {

/// Static memory of the element: session and box.
inline constexpr std::size_t kRdsMemoryBytes = 2048;

}  // namespace radio
