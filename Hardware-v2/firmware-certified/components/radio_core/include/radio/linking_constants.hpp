// uses-cert: stamp-file GOLD C227-63F4-576A-D714
/// @file
/// Numbers of the DAB linking commands of the Si4684 (AN649 p.190-211).
#pragma once

#include <cstddef>
#include <cstdint>

namespace radio {

/// DAB_GET_SERVICE_LINKING_INFO, DAB_GET_FREQ_INFO and
/// DAB_GET_OE_SERVICES_INFO.
constexpr std::uint8_t kOpDabGetServiceLinking = 0xB7;
constexpr std::uint8_t kOpDabGetFreqInfo = 0xBF;
constexpr std::uint8_t kOpDabGetOeServices = 0xC1;

/// Zero arguments before SERVICEID in 0xB7 and 0xC1.
constexpr std::size_t kLinkQueryPadBytes = 2;

/// Fixed capacities: more is dropped.
constexpr std::size_t kMaxLinkageSets = 4;
constexpr std::size_t kMaxLinkIds = 12;
constexpr std::size_t kMaxOtherEnsembles = 12;
constexpr std::size_t kMaxFrequencyEntries = 16;
constexpr std::size_t kAfMaxCandidates = 6;

/// 0xB7 and 0xC1 payload: SIZE, count, one spare byte, then the items.
constexpr std::size_t kLinkCountAt = 2;
constexpr std::size_t kLinkItemsAt = 4;

/// One linkage segment: LSN, flags, NUM_LINKS, then the identifiers.
constexpr std::size_t kSegmentFlagsAt = 2;
constexpr std::size_t kSegmentCountAt = 3;
constexpr std::size_t kSegmentHeaderBytes = 4;
constexpr std::size_t kLinkIdBytes = 4;
constexpr std::size_t kEnsembleIdBytes = 2;

/// Bits of the flags of a segment.
constexpr std::uint8_t kLinkActiveBit = 0x80;
constexpr std::uint8_t kLinkHardBit = 0x02;
constexpr unsigned kLinkKindShift = 4;
constexpr std::uint8_t kLinkKindMask = 0x03;

/// 0xBF payload: LENGTH_FI_LIST, then entries of twelve bytes.
constexpr std::size_t kFiListAt = 4;
constexpr std::size_t kFiEntryBytes = 12;
constexpr std::size_t kFiFrequencyAt = 4;
constexpr std::size_t kFiIndexAt = 8;
constexpr std::size_t kFiRnmAt = 9;

/// R&M of EN 300 401: a DAB ensemble, FM with RDS.
constexpr std::uint8_t kRnmDabEnsemble = 0x00;
constexpr std::uint8_t kRnmFmRds = 0x08;

/// Hertz in a kilohertz.
constexpr std::uint32_t kHzPerKhz = 1000;

/// Bytes read for a linking reply.
constexpr std::size_t kLinkReplyBytes = 1024;

/// The PI of a programme service is the low half of its identifier.
constexpr std::uint32_t kPiMask = 0xFFFF;

}  // namespace radio
