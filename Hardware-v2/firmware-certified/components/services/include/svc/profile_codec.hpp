// uses-cert: stamp-file GOLD CACD-8FB5-EFEB-8C7A
/// @file
/// Stored form of the profiles: version, one fixed-length record per source
/// and CRC-32.
#pragma once

#include <cstdint>
#include <expected>
#include <span>
#include <vector>

#include "svc/profile_set.hpp"

namespace svc {

/// Why stored bytes are not the profiles.
enum class ProfileDecodeError : std::uint8_t { UnknownVersion, Corrupt };

/// Turns the profiles into the bytes that are stored.
// uses-cert: stamp GOLD EE5B-7F12-AEA7-7028
class ProfileCodec {
public:
    /// The bytes of the profiles.
    [[nodiscard]] static std::vector<std::uint8_t> encode(
        const ProfileSet& set);

    /// All the profiles held by the bytes, or why they are refused.
    [[nodiscard]] static std::expected<ProfileSet, ProfileDecodeError>
    decode(std::span<const std::uint8_t> bytes);
};

}  // namespace svc
