// uses-cert: stamp-file GOLD 7BEB-A3E6-0A0F-58F3
/// @file
/// Replies of GET_DIGITAL_SERVICE_DATA for the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "fake_radio_spi.hpp"
#include "service_data_test_constants.hpp"

namespace radio_test {

/// What the header of a reply says.
// uses-cert: stamp GOLD D00E-DFA3-1739-6AF4
struct HeaderFields {
    /// RESP4.
    std::uint8_t flags{0};
    /// BUFF_COUNT.
    std::uint8_t waiting{1};
    /// SRV_STATE.
    std::uint8_t state{0};
    /// DATA_SRC and DSCTy.
    std::uint8_t source{kSrcPadLabel};
    /// SERVICE_ID.
    std::uint32_t service{kDataService};
    /// NUM_SEGS.
    std::uint16_t total{0};
    /// COMP_ID.
    std::uint32_t component{kDataComponent};
};

/// Adds a number, low byte first.
// uses-cert: stamp GOLD 2786-8ECA-0B00-A5D7
inline void addLe16(Bytes& out, std::uint16_t value)
{
    out.push_back(static_cast<std::uint8_t>(value));
    out.push_back(static_cast<std::uint8_t>(value >> kByteShift));
}

/// Adds a number, low byte first.
// uses-cert: stamp GOLD FD14-CE86-6324-FB29
inline void addLe32(Bytes& out, std::uint32_t value)
{
    addLe16(out, static_cast<std::uint16_t>(value));
    addLe16(out, static_cast<std::uint16_t>(value >> kHalfShift));
}

/// Lead-in, status and header; the BYTE_COUNT it announces.
// uses-cert: stamp GOLD F057-868D-D89B-F6F4
inline Bytes dataHeader(const HeaderFields& fields, std::uint16_t count)
{
    Bytes out = {0, kCtsOk, 0, 0, 0};
    out.insert(out.end(), {fields.flags, fields.waiting, fields.state,
                           fields.source});
    addLe32(out, fields.service);
    addLe32(out, fields.component);
    addLe16(out, 0);
    addLe16(out, count);
    addLe16(out, 1);
    addLe16(out, fields.total);
    return out;
}

/// A whole block reply.
// uses-cert: stamp GOLD B030-5247-7DEA-8FF3
inline Bytes blockReply(const HeaderFields& fields,
                        std::span<const std::uint8_t> payload)
{
    Bytes out =
        dataHeader(fields, static_cast<std::uint16_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

}  // namespace radio_test
