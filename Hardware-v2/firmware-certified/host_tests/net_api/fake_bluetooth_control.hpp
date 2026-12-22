// uses-cert: stamp-file GOLD 3D9E-69DD-18F1-B8DD
/// @file
/// Fake of the port that drives the Bluetooth module.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/bluetooth_control.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// What the module was asked.
// uses-cert: stamp GOLD 54AE-C39E-80E4-EBA9
struct BtControlCalls {
    /// Power requests, in order.
    std::vector<api::BtPower> powers;
    /// Deadline of every power request.
    std::vector<core::Delay<core::ms>> deadlines;
    /// Pairing requests, in order.
    std::vector<api::PairingRequest> pairings;
    /// Disconnections asked.
    std::size_t disconnects = 0;
    /// Attempts set, in order.
    std::vector<api::ReconnectAttempts> attempts;
    /// Codec masks set, in order.
    std::vector<api::A2dpCodecMask> masks;
};

/// A module that records what it was asked.
// uses-cert: stamp GOLD D9E9-288D-876F-AC0A
class FakeBluetoothControl final : public api::IBluetoothControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// The calls received.
    BtControlCalls calls;
    /// How many calls were made.
    std::size_t writes = 0;

    /// Records the switch.
    // uses-cert: stamp GOLD 4FAF-6B11-BE2C-6568
    [[nodiscard]] std::expected<void, api::PortFailure> power(
        api::BtPower target, core::Delay<core::ms> deadline) override
    {
        calls.powers.push_back(target);
        calls.deadlines.push_back(deadline);
        return outcome();
    }

    /// Records the request.
    // uses-cert: stamp GOLD 2536-0BB1-3925-8407
    [[nodiscard]] std::expected<void, api::PortFailure> pairing(
        api::PairingRequest request) override
    {
        calls.pairings.push_back(request);
        return outcome();
    }

    /// Counts the disconnection.
    // uses-cert: stamp GOLD DB00-1524-577F-6084
    [[nodiscard]] std::expected<void, api::PortFailure> disconnect() override
    {
        ++calls.disconnects;
        return outcome();
    }

    /// Records the attempts.
    // uses-cert: stamp GOLD 831A-19BC-EE99-545E
    [[nodiscard]] std::expected<void, api::PortFailure> autoReconnect(
        api::ReconnectAttempts times) override
    {
        calls.attempts.push_back(times);
        return outcome();
    }

    /// Records the mask.
    // uses-cert: stamp GOLD DCFF-8F7D-2987-FA41
    [[nodiscard]] std::expected<void, api::PortFailure> codecs(
        api::A2dpCodecMask mask) override
    {
        calls.masks.push_back(mask);
        return outcome();
    }

private:
    // uses-cert: stamp GOLD 5529-B10F-46FB-4FEB
    std::expected<void, api::PortFailure> outcome()
    {
        ++writes;
        return outcomeOf(failure);
    }
};

}  // namespace api_test
