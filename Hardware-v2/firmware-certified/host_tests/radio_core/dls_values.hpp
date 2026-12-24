// uses-cert: stamp-file GOLD 0515-1BAF-4091-8525
/// @file
/// Builders of the DLS blocks of the host tests.
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <string_view>
#include <vector>

#include "dls_test_constants.hpp"

namespace radio_test {

/// The bytes of one DLS payload.
using DlsPayload = std::vector<std::byte>;

/// Bytes from numbers.
// uses-cert: stamp GOLD F6B8-E03A-0A13-8A9A
inline DlsPayload payloadOf(std::initializer_list<std::uint8_t> values)
{
    DlsPayload out;
    for (const std::uint8_t value : values) {
        out.push_back(static_cast<std::byte>(value));
    }
    return out;
}

/// A message with its prefix.
// uses-cert: stamp GOLD C87D-F719-1DAA-DA21
inline DlsPayload messageOf(std::string_view text,
                            std::uint8_t first = kPrefixMessage)
{
    DlsPayload out = payloadOf({first, kSetEbu});
    for (const char each : text) {
        out.push_back(static_cast<std::byte>(each));
    }
    return out;
}

/// A DL Plus command with one tag.
// uses-cert: stamp GOLD 466A-DB95-33E4-9945
inline DlsPayload plusOf(std::uint8_t head,
                         std::uint8_t type,
                         std::uint8_t start,
                         std::uint8_t extra)
{
    return payloadOf(
        {kPrefixPlus, kLinkZero, head, type, start, extra});
}

/// The title and the artist of "Song by Band".
// uses-cert: stamp GOLD 7BE4-7F5C-78EB-01D5
inline DlsPayload songAndBand()
{
    return payloadOf({kPrefixPlus, kLinkZero, kRunningTwoTags, kTypeTitle,
                      kTitleStart, kTitleExtra, kTypeArtist, kArtistStart,
                      kArtistExtra});
}

}  // namespace radio_test
