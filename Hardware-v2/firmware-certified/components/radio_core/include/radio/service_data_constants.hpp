// uses-cert: stamp-file GOLD 776D-B264-B827-6A2B
/// @file
/// Numbers of GET_DIGITAL_SERVICE_DATA (AN649 p.175-178).
#pragma once

#include <cstddef>
#include <cstdint>

#include "radio/radio_constants.hpp"

namespace radio {

constexpr std::uint8_t kOpGetDigitalServiceData = 0x84;

/// ARG1: take and acknowledge, or only look at the queue.
constexpr std::uint8_t kDataAckArg = 0x01;
constexpr std::uint8_t kDataStatusOnlyArg = 0x10;

/// Header of the reply, as indices into the payload (RESP4 on).
constexpr std::size_t kDataFlagsAt = 0;
constexpr std::size_t kDataBuffersAt = 1;
constexpr std::size_t kDataStateAt = 2;
constexpr std::size_t kDataSourceAt = 3;
constexpr std::size_t kDataServiceAt = 4;
constexpr std::size_t kDataComponentAt = 8;
constexpr std::size_t kDataByteCountAt = 14;
constexpr std::size_t kDataNumberAt = 16;
constexpr std::size_t kDataTotalAt = 18;
constexpr std::size_t kDataHeaderBytes = 20;

/// DSRVOVFLINT: blocks were lost because the queue was full.
constexpr std::uint8_t kDataOverflowBit = 0x02;

/// DATA_SRC is the two high bits of its byte, DSCTy the rest.
constexpr unsigned kDataSourceShift = 6;
constexpr std::uint8_t kDataTypeMask = 0x3F;

/// Values DATA_SRC and SRV_STATE may take.
constexpr std::uint8_t kDataSourceCount = 3;
constexpr std::uint8_t kServiceStateCount = 5;

/// Bytes read to see a header.
constexpr std::size_t kDataHeaderReplyBytes =
    kReplyLeadInBytes + kStatusBytes + kDataHeaderBytes;

/// Longest reply read: the longest transfer the SPI is set up for. A data
/// block that does not fit is discarded; a DLS always fits.
constexpr std::size_t kServiceReplyBytes =
    kHostLoadHeaderBytes + kMaxHostLoadPayload;

/// Blocks the chip queues at most, so read in one turn.
constexpr std::size_t kDataBlocksPerDrain = 8;

}  // namespace radio
