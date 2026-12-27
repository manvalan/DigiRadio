// uses-cert: stamp-file GOLD CDF6-4DD2-B067-034E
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

constexpr std::uint8_t kOpDabDigradStatus = 0xB2;

/// ARG1 bit of DAB_DIGRAD_STATUS that clears the seek/tune interrupt.
constexpr std::uint8_t kDabStcAckArg = 0x01;

/// DAB_GET_EVENT_STATUS, its ARG1 bit that acknowledges the events, and
/// the flag of a new service list in RESP4, the first payload byte.
constexpr std::uint8_t kOpDabGetEventStatus = 0xB3;
constexpr std::uint8_t kDabEventAckArg = 0x01;
constexpr std::size_t kEventFlagsAt = 0;
constexpr std::uint8_t kEventServiceListBit = 0x01;
/// The six event bits the chip defines in RESP4.
constexpr std::uint8_t kEventKnownBits = 0x3F;
constexpr std::size_t kEventPayloadBytes = kEventFlagsAt + 1;

constexpr std::uint8_t kOpGetDigitalServiceList = 0x80;

/// DAB_GET_ENSEMBLE_INFO (AN649, command 0xB4): EID in RESP4-5, the label
/// of sixteen characters in RESP6-21.
constexpr std::uint8_t kOpDabGetEnsembleInfo = 0xB4;
constexpr std::size_t kEnsembleIdAt = 0;
constexpr std::size_t kEnsembleLabelAt = 2;
constexpr std::size_t kEnsemblePayloadBytes = kEnsembleLabelAt + 16;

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

/// DAB_DIGRAD_STATUS reply, as indices into the payload, which starts at
/// RESP4. TUNE_INDEX (RESP16) is from AN649, the legacy does not read it.
constexpr std::size_t kDigradFlagsAt = 1;
constexpr std::size_t kDigradRssiAt = 2;
constexpr std::size_t kDigradSnrAt = 3;
constexpr std::size_t kDigradFicQualityAt = 4;
constexpr std::size_t kDigradCnrAt = 5;
constexpr std::size_t kDigradFibErrorsAt = 6;
constexpr std::size_t kDigradTuneIndexAt = 12;
constexpr std::size_t kDigradPayloadBytes = kDigradTuneIndexAt + 1;

/// FAST_DECT (RESP22, AN649 p. 180): above 4 a DAB signal is there, even
/// when the ensemble is not acquired. A shorter reply has none.
constexpr std::size_t kDigradFastDetectAt = 18;
constexpr std::size_t kDigradFullPayloadBytes = kDigradFastDetectAt + 1;

/// Flags of RESP5: ensemble acquired, FIC errors now.
constexpr std::uint8_t kDigradAcquiredBit = 0x04;
constexpr std::uint8_t kDigradFicErrorBit = 0x08;

/// GET_DIGITAL_SERVICE_LIST reply, as indices into the payload (RESP4 on):
/// SIZE (counting itself), version, number of services, padding.
constexpr std::size_t kListSizeAt = 0;
/// Bytes of SIZE itself, which SIZE does not count (AN649 table 14: "not
/// including List Size"): the list is SIZE plus these bytes.
constexpr std::size_t kListSizeFieldBytes = 2;
constexpr std::size_t kListCountAt = 4;
constexpr std::size_t kListHeaderBytes = 8;

/// One service: id, type, component count, two bytes, 16 label bytes;
/// then four bytes per component, the first two its id.
constexpr std::size_t kServiceTypeAt = 4;
constexpr std::size_t kServiceComponentCountAt = 5;
constexpr std::size_t kServiceLabelAt = 8;
constexpr std::size_t kDabLabelBytes = 16;
constexpr std::size_t kServiceFixedBytes = kServiceLabelAt + kDabLabelBytes;
constexpr std::size_t kComponentBytes = 4;

/// The component count is the low four bits of its byte.
constexpr std::uint8_t kComponentCountMask = 0x0F;

/// Limits of a list; more is refused. The components limit is the largest
/// count the four bits can say.
constexpr std::size_t kMaxDabServices = 32;
constexpr std::size_t kMaxDabComponents = kComponentCountMask;
constexpr std::size_t kMaxServiceListBytes =
    kListHeaderBytes +
    kMaxDabServices *
        (kServiceFixedBytes + kMaxDabComponents * kComponentBytes);

}  // namespace radio
