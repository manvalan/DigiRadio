// uses-cert: stamp-file GOLD BCEB-2398-E230-4D37
/// @file
/// Numbers of the DAB side of the Si4684 (AN649) and the Band III plan.
/// Nothing else in the DAB code holds a number.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace radio {

/// Channels of the Band III plan, 5A to 13F.
constexpr std::size_t kDabChannelCount = 38;

/// Centre frequency of each channel in kHz (ETSI EN 300 401), in the order
/// the chip gets them, so a channel index is also the chip's FREQ_INDEX.
constexpr std::array<std::uint32_t, kDabChannelCount> kDabChannelKhz = {
    174928, 176640, 178352, 180064, 181936, 183648, 185360, 187072,
    188928, 190640, 192352, 194064, 195936, 197648, 199360, 201072,
    202928, 204640, 206352, 208064, 209936, 211648, 213360, 215072,
    216928, 218640, 220352, 222064, 223936, 225648, 227360, 229072,
    230784, 232496, 234208, 235776, 237488, 239200};

/// Name of each channel, in the same order.
constexpr std::array<std::string_view, kDabChannelCount> kDabChannelNames = {
    "5A",  "5B",  "5C",  "5D",  "6A",  "6B",  "6C",  "6D",  "7A",  "7B",
    "7C",  "7D",  "8A",  "8B",  "8C",  "8D",  "9A",  "9B",  "9C",  "9D",
    "10A", "10B", "10C", "10D", "11A", "11B", "11C", "11D", "12A", "12B",
    "12C", "12D", "13A", "13B", "13C", "13D", "13E", "13F"};

/// DAB opcodes.
constexpr std::uint8_t kOpDabTuneFreq = 0xB0;

/// Antenna capacitor value that lets the chip choose.
constexpr std::uint16_t kDabAntCapAuto = 0;

constexpr std::uint8_t kOpDabDigradStatus = 0xB2;

/// ARG1 bit of DAB_DIGRAD_STATUS that clears the seek/tune interrupt.
constexpr std::uint8_t kDabStcAckArg = 0x01;

constexpr std::uint8_t kOpGetDigitalServiceList = 0x80;

constexpr std::uint8_t kOpStartDigitalService = 0x81;
constexpr std::uint8_t kOpStopDigitalService = 0x82;

/// SERTYPE of an audio service, the only kind the radio plays.
constexpr std::uint8_t kDabServiceTypeAudio = 0;

/// Zero bytes between SERTYPE and the service id.
constexpr std::size_t kServicePadBytes = 2;

constexpr std::uint8_t kOpDabSetFreqList = 0xB8;

/// Header of DAB_SET_FREQ_LIST (opcode, count, two zeros), size of one
/// frequency, and size of the command with the whole plan. It is larger
/// than a SiCommand, so it has its own buffer type.
constexpr std::size_t kFreqListHeaderBytes = 4;
constexpr std::size_t kFreqBytes = 4;
constexpr std::size_t kDabFreqListBytes =
    kFreqListHeaderBytes + kDabChannelCount * kFreqBytes;

}  // namespace radio
