// uses-cert: stamp-file GOLD 7920-98D6-8839-D2DF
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
// uses-cert: stamp GOLD 5A32-F51C-A697-5AFF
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
// uses-cert: stamp GOLD E604-FE4A-9E70-2533
class FakeBluetoothControl final : public api::IBluetoothControl {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// The calls received.
    BtControlCalls calls;
    /// How many calls were made.
    std::size_t writes = 0;

    /// Records the switch.
    // uses-cert: stamp GOLD 78A7-D1B9-0A07-B7C8
    [[nodiscard]] std::expected<void, api::PortFailure> power(
        api::BtPower target, core::Delay<core::ms> deadline) override
    {
        calls.powers.push_back(target);
        calls.deadlines.push_back(deadline);
        return outcome();
    }

    /// Records the request.
    // uses-cert: stamp GOLD 3B27-8D50-D9DB-ED4B
    [[nodiscard]] std::expected<void, api::PortFailure> pairing(
        api::PairingRequest request) override
    {
        calls.pairings.push_back(request);
        return outcome();
    }

    /// Counts the disconnection.
    // uses-cert: stamp GOLD CD21-13CC-4647-329E
    [[nodiscard]] std::expected<void, api::PortFailure> disconnect() override
    {
        ++calls.disconnects;
        return outcome();
    }

    /// Records the attempts.
    // uses-cert: stamp GOLD F322-A38B-A840-C680
    [[nodiscard]] std::expected<void, api::PortFailure> autoReconnect(
        api::ReconnectAttempts times) override
    {
        calls.attempts.push_back(times);
        return outcome();
    }

    /// Records the mask.
    // uses-cert: stamp GOLD 0FDB-1A72-5334-B521
    [[nodiscard]] std::expected<void, api::PortFailure> codecs(
        api::A2dpCodecMask mask) override
    {
        calls.masks.push_back(mask);
        return outcome();
    }

private:
    // uses-cert: stamp GOLD E7C2-A1B0-4742-2879
    std::expected<void, api::PortFailure> outcome()
    {
        ++writes;
        return outcomeOf(failure);
    }
};

}  // namespace api_test
