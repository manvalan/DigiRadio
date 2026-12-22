// uses-cert: stamp-file GOLD B651-9DF0-644F-1C8E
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
// uses-cert: stamp GOLD EDDA-0CCC-B001-C14D
inline DlsPayload payloadOf(std::initializer_list<std::uint8_t> values)
{
    DlsPayload out;
    for (const std::uint8_t value : values) {
        out.push_back(static_cast<std::byte>(value));
    }
    return out;
}

/// A message with its prefix.
// uses-cert: stamp GOLD 2ED2-F1B3-57B4-029F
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
// uses-cert: stamp GOLD 2C97-F653-E4DE-7B62
inline DlsPayload plusOf(std::uint8_t head,
                         std::uint8_t type,
                         std::uint8_t start,
                         std::uint8_t extra)
{
    return payloadOf(
        {kPrefixPlus, kLinkZero, head, type, start, extra});
}

/// The title and the artist of "Song by Band".
// uses-cert: stamp GOLD 4603-B3EA-2151-DC11
inline DlsPayload songAndBand()
{
    return payloadOf({kPrefixPlus, kLinkZero, kRunningTwoTags, kTypeTitle,
                      kTitleStart, kTitleExtra, kTypeArtist, kArtistStart,
                      kArtistExtra});
}

}  // namespace radio_test
