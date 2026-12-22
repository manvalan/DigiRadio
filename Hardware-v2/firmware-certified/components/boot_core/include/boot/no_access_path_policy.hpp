// uses-cert: stamp-file GOLD EF89-AEB4-35DD-B2C2
/// @file
/// When production leaves for the safe image for lack of any way in. It does
/// so only for a board that is off the network and holds neither the BLE
/// password nor the access point secret, which no one could ever reach again.
#pragma once

#include <cstdint>

#include "core/point.hpp"

namespace boot {

/// Whether the board holds a way for someone to reach it without a network.
enum class WaysIn : std::uint8_t {
    /// Neither the BLE password nor the access point secret.
    None,
    /// At least one of them, or it cannot be told that both are missing.
    Some,
};

/// The stored ways into the board: the BLE password and the access point
/// secret.
// uses-cert: stamp GOLD A90E-B31A-F283-E1F3
class IStoredWaysIn {
public:
    /// Lets the concrete source release its resources.
    virtual ~IStoredWaysIn() = default;

    /// What the board holds now.
    [[nodiscard]] virtual WaysIn look() const = 0;
};

/// Whether the station is on the network now.
enum class NetworkReach : std::uint8_t {
    /// The station holds an address.
    Online,
    /// No credentials, or a network that is not there.
    Offline,
};

/// What the policy asks for.
enum class NoAccessVerdict : std::uint8_t {
    /// Stay in this image.
    Stay,
    /// Leave for the safe image.
    GoToSafe,
};

/// Asks for the safe image when the board has been off the network for
/// kNoAccessPathSafeDelay in a row and then holds no way in. The stored ways
/// are looked at only then, and once per delay. Once GoToSafe, it stays so.
// uses-cert: stamp GOLD 19E7-508E-3CE5-3B84
class NoAccessPathPolicy {
public:
    /// Counts the first delay from the given instant.
    explicit NoAccessPathPolicy(core::Instant<core::ms> start) noexcept;

    /// Takes in what the board shows at the given instant.
    void observe(NetworkReach reach, const IStoredWaysIn& stored,
                 core::Instant<core::ms> now);

    /// The decision reached so far.
    [[nodiscard]] NoAccessVerdict verdict() const noexcept;

private:
    core::Instant<core::ms> since_;
    NoAccessVerdict verdict_ = NoAccessVerdict::Stay;
};

}  // namespace boot
