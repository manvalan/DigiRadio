// uses-cert: stamp-file GOLD EBAD-0730-BD08-B389
/// @file
/// Numbers of the RDS tests.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "radio/rds_constants.hpp"

namespace radio_test {

/// Blocks of a group.
inline constexpr std::size_t kBlocks = 4;

/// Bits of a byte.
inline constexpr unsigned kRdsByteWidth = 8;

/// Bytes of a whole FM_RDS_STATUS reply: lead-in, status, RESP4 to 19.
inline constexpr std::size_t kRdsReplyLength = 21;

/// STATUS0 with ERR_CMD.
inline constexpr std::uint8_t kReplyErr = 0x40;

/// STATUS0 with CTS.
inline constexpr std::uint8_t kReplyCts = 0x80;

/// Places of RESP5, RESP10 and RESP11 in the whole reply.
inline constexpr std::size_t kRdsFlagsOffset = 6;
inline constexpr std::size_t kRdsUsedOffset = 11;
inline constexpr std::size_t kRdsGroupOffset = 12;

/// RESP5: synchronized; groups lost.
inline constexpr std::uint8_t kFlagSync = 0x02;
inline constexpr std::uint8_t kFlagLost = 0x01;

/// Error bytes: BLEB at 1 (corrected), 2 and 3 (rejected).
inline constexpr std::uint8_t kBleBCorrected = 0x10;
inline constexpr std::uint8_t kBleBHeavy = 0x20;
inline constexpr std::uint8_t kBleBLost = 0x30;

/// Error byte with BLE A=0, B=1, C=2, D=3.
inline constexpr std::uint8_t kBleRising = 0x1B;

/// Four different blocks.
inline constexpr std::array<std::uint16_t, kBlocks> kWords = {
    0x5204, 0x2015, 0x4142, 0x4344};

/// The group code of kWords: type 2, version A.
inline constexpr std::uint8_t kWordsCode = 4;

/// Bytes of FM_RDS_STATUS without and with INTACK.
inline constexpr std::array<std::uint8_t, 2> kRdsStatusKeep = {0x34, 0x00};
inline constexpr std::array<std::uint8_t, 2> kRdsStatusAck = {0x34, 0x01};

/// More groups than the FIFO holds.
inline constexpr std::uint8_t kBeyondFifo = 26;

}  // namespace radio_test

namespace radio_test {

/// Two PI codes.
inline constexpr std::uint16_t kPi = 0x5204;
inline constexpr std::uint16_t kOtherPi = 0x5205;

/// Block B of group 0A with PTY 10 and with PTY 15.
inline constexpr std::uint16_t kPtyTenBlock = 0x0140;
inline constexpr std::uint16_t kPtyFifteenBlock = 0x01E0;
inline constexpr std::uint8_t kPtyTen = 10;

/// Past the last programme type.
inline constexpr std::uint8_t kBeyondPty = 32;

/// Error bytes of block A: 1 and 2 corrected bits fields.
inline constexpr std::uint8_t kBleACorrected = 0x40;
inline constexpr std::uint8_t kBleAHeavy = 0x80;

}  // namespace radio_test

namespace radio_test {

/// Block B of group 0B (segment 0) and 0A.
inline constexpr std::uint16_t kType0B = 0x0800;

/// Segments of a PS.
inline constexpr std::size_t kPsSegmentCount = 4;

/// Error bytes: all blocks corrected; block D badly corrected.
inline constexpr std::uint8_t kBleAllCorrected = 0x55;
inline constexpr std::uint8_t kBleDHeavy = 0x02;

}  // namespace radio_test

namespace radio_test {

/// Block B of groups 2A and 2B (segment 0) and the A/B flag.
inline constexpr std::uint16_t kType2A = 0x2000;
inline constexpr std::uint16_t kType2B = 0x2800;
inline constexpr std::uint16_t kRtFlagBit = 0x10;

/// Characters of one 2A segment.
inline constexpr std::size_t kRtWidthA = 4;

}  // namespace radio_test

namespace radio_test {

/// Block B of group 3A carrying the RT+ group 11A.
inline constexpr std::uint16_t kType3A = 0x3000;
inline constexpr std::uint16_t kCarrierCode = 22;

/// The RT+ application id and another one.
inline constexpr std::uint16_t kRtPlusAid = 0x4BD7;
inline constexpr std::uint16_t kOtherAid = 0xCD46;

/// Blocks B, C and D of an RT+ group.
using RtPlusWords = std::array<std::uint16_t, 3>;

/// The text of the legacy RT+ vectors, padded to whole segments.
inline constexpr std::string_view kSongText =
    "Vasco Rossi - Albachiara\r   ";
inline constexpr std::string_view kArtistText = "Vasco Rossi";
inline constexpr std::string_view kTitleText = "Albachiara";

/// Artist at 0 for 11, title at 14 for 10, item running.
inline constexpr RtPlusWords kSongTags = {0xB008, 0x8014, 0x09C9};

/// The same with the item not running.
inline constexpr RtPlusWords kStoppedTags = {0xB000, 0x8014, 0x09C9};

/// Title then artist, past the end of the text and dummy.
inline constexpr RtPlusWords kBeyondTags = {0xB008, 0x3F82, 0x0000};

/// Title from 14 to beyond the end of the text.
inline constexpr RtPlusWords kLongTitleTags = {0xB008, 0x277E, 0x0000};

}  // namespace radio_test

namespace radio_test {

/// Block C with AF codes 178 and 152, as the legacy vectors.
inline constexpr std::uint16_t kTwoCodes = 0xB298;
inline constexpr std::int32_t kKhz178 = 105300;
inline constexpr std::int32_t kKhz152 = 102700;

/// Block B of group 0A.
inline constexpr std::uint16_t kType0A = 0x0000;

/// Codes 1 and 204, the ends of the band.
inline constexpr std::uint16_t kEndCodes = 0x01CC;
inline constexpr std::int32_t kKhzFirst = 87600;
inline constexpr std::int32_t kKhzLast = 107900;

/// Filler (205) and count marker (224); zero and 255.
inline constexpr std::uint16_t kFillerCodes = 0xCDE0;
inline constexpr std::uint16_t kUnusedCodes = 0x00FF;

/// The LF/MF marker 250 followed by an LF/MF code.
inline constexpr std::uint16_t kLowBandCodes = 0xFA10;

/// Error byte of block C.
inline constexpr std::uint8_t kBleCCorrected = 0x04;

/// More codes than the list holds, two per group.
inline constexpr std::uint16_t kFirstPair = 0x0102;
inline constexpr std::uint16_t kPairStep = 0x0202;
inline constexpr std::size_t kPairsBeyondList = 14;

}  // namespace radio_test

namespace radio_test {

/// Blocks B, C and D of 4A groups for 22/12/2026 (MJD 61396) with a local
/// offset of one hour, coded as redsea reads them.
using ClockWords = std::array<std::uint16_t, 3>;
inline constexpr ClockWords kAt0530 = {0x4001, 0xDFA8, 0x5782};
inline constexpr ClockWords kAt0531 = {0x4001, 0xDFA8, 0x57C2};
inline constexpr ClockWords kAt0545 = {0x4001, 0xDFA8, 0x5B42};

/// 1797917400 s: 05:30 UTC of that day.
inline constexpr std::int64_t kUnixAt0530 = 1797917400;

/// Not set (all zero), hour 24, minute 60, before 1970 and after 2099.
inline constexpr ClockWords kNotSet = {0x4000, 0x0000, 0x0000};
inline constexpr ClockWords kHour24 = {0x4001, 0xDFA9, 0x8002};
inline constexpr ClockWords kMinute60 = {0x4001, 0xDFA8, 0x5F02};
inline constexpr ClockWords kBefore1970 = {0x4001, 0x3D14, 0x0002};
inline constexpr ClockWords kAfter2099 = {0x4002, 0xB00A, 0x0002};

/// The last minute of 2099.
inline constexpr ClockWords kLastMinute = {0x4002, 0xB009, 0x7EC2};
inline constexpr std::int64_t kUnixLastMinute = 4102444740;

/// Reading instants: one minute later, within and beyond the 2 s.
inline constexpr std::int64_t kReadMs = 100000;
inline constexpr std::int64_t kMinuteLaterMs = 160000;
inline constexpr std::int64_t kWithinMs = 162000;
inline constexpr std::int64_t kBeyondMs = 162001;

/// Error byte of block D badly corrected.
inline constexpr std::uint8_t kBleDLost = 0x03;

}  // namespace radio_test

namespace radio_test {

/// Groups that confirm a name: its four segments twice.
inline constexpr std::size_t kNameGroups = 8;

}  // namespace radio_test

namespace radio_test {

/// Turns of the race between the radio task and a reader.
inline constexpr std::size_t kPublications = 1000;

}  // namespace radio_test
