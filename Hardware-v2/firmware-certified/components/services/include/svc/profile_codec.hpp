// uses-cert: stamp-file GOLD 755F-3A5D-997F-5328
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
// uses-cert: stamp GOLD E76C-2440-E0BD-FF11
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
