// uses-cert: stamp-file GOLD F99D-A060-0349-51E9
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
// uses-cert: stamp GOLD 1C51-434B-4E17-4BB8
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

/// Whether the running image is still on trial.
enum class ImageTrust : std::uint8_t {
    /// Not confirmed yet: leaving for the safe image protects the board.
    OnTrial,
    /// Confirmed: it never leaves by itself for lack of a way in.
    Confirmed,
};

/// What the policy asks for.
enum class NoAccessVerdict : std::uint8_t {
    /// Stay in this image.
    Stay,
    /// Leave for the safe image.
    GoToSafe,
};

/// Asks for the safe image when a board whose image is on trial has been off
/// the network for kNoAccessPathSafeDelay in a row and then holds no way in.
/// The stored ways are looked at only then, and once per delay. Once GoToSafe,
/// it stays so while the image is on trial. With a confirmed image the verdict
/// is Stay and the stored ways are not read.
// uses-cert: stamp GOLD 726E-0960-E121-36F5
class NoAccessPathPolicy {
public:
    /// Counts the first delay from the given instant.
    explicit NoAccessPathPolicy(core::Instant<core::ms> start) noexcept;

    /// Takes in what the board shows at the given instant.
    void observe(NetworkReach reach, ImageTrust trust,
                 const IStoredWaysIn& stored, core::Instant<core::ms> now);

    /// The decision reached so far.
    [[nodiscard]] NoAccessVerdict verdict() const noexcept;

private:
    core::Instant<core::ms> since_;
    NoAccessVerdict verdict_ = NoAccessVerdict::Stay;
};

}  // namespace boot
