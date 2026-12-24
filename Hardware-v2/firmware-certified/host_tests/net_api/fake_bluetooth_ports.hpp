// uses-cert: stamp-file GOLD A9FD-5DDD-F0AD-89AF
/// @file
/// Fakes of the Bluetooth ports.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "api/bluetooth_speaker_store.hpp"
#include "api/bluetooth_state.hpp"
#include "bluetooth_test_constants.hpp"
#include "fake_answer.hpp"
#include "fake_outcome.hpp"

namespace api_test {

/// The speaker of the tests.
// uses-cert: stamp GOLD 25F0-EC2E-AC7A-2D88
inline api::BtSpeaker boseSpeaker()
{
    return {core::MacAddress(kSpeakerMac), *api::BtPeerName::make("Bose")};
}

/// The cached state of the module.
// uses-cert: stamp GOLD 51FC-3ACA-580B-E45F
class FakeBluetoothState final : public api::IBluetoothState {
public:
    /// Failure every query answers, when set.
    std::optional<api::PortFailure> failure;
    /// What status() answers.
    api::BtStatusView view;
    /// What paired() answers.
    std::vector<api::BtDeviceView> devices;
    /// What codec() answers.
    api::A2dpCodec negotiated = api::A2dpCodec::Unknown;
    /// Queries received.
    mutable std::size_t reads = 0;

    /// The chosen status.
    // uses-cert: stamp GOLD 6BA4-DC6F-CE8F-AC6B
    [[nodiscard]] std::expected<api::BtStatusView, api::PortFailure> status()
        const override
    {
        countQuery();
        return answerOf(failure, view);
    }

    /// The chosen list.
    [[nodiscard]] std::expected<std::vector<api::BtDeviceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 8039-C087-C45F-1026
    paired() const override
    {
        countQuery();
        return answerOf(failure, devices);
    }

    /// The chosen codec.
    // uses-cert: stamp GOLD 9B01-1F3A-D5FA-21A1
    [[nodiscard]] std::expected<api::A2dpCodec, api::PortFailure> codec()
        const override
    {
        countQuery();
        return answerOf(failure, negotiated);
    }

private:
    // uses-cert: stamp GOLD 7517-E6EA-B52D-6DFB
    void countQuery() const { ++reads; }
};

/// The saved speaker.
// uses-cert: stamp GOLD 34AD-1E33-6D42-947E
class FakeSpeakerStore final : public api::IBluetoothSpeakerStore {
public:
    /// Failure every call answers, when set.
    std::optional<api::PortFailure> failure;
    /// What is saved.
    std::optional<api::BtSpeaker> speaker;
    /// Queries received.
    mutable std::size_t reads = 0;
    /// Changes asked.
    std::size_t writes = 0;
    /// What clear() says of the pairing.
    api::BtUnpairing unpairing = api::BtUnpairing::Confirmed;

    /// Keeps the speaker.
    // uses-cert: stamp GOLD 9D76-5ECD-8B1A-EAA5
    [[nodiscard]] std::expected<void, api::PortFailure> save(
        const api::BtSpeaker& wanted) override
    {
        return change(wanted);
    }

    /// Forgets the speaker.
    // uses-cert: stamp GOLD 9283-BADB-E9FF-2F87
    [[nodiscard]] std::expected<api::BtUnpairing, api::PortFailure> clear()
        override
    {
        return change(std::nullopt).transform(
            [this] { return unpairing; });
    }

    /// The saved speaker.
    [[nodiscard]] std::expected<std::optional<api::BtSpeaker>,
                                api::PortFailure>
    // uses-cert: stamp GOLD B2AF-2847-0CDB-8A11
    saved() const override
    {
        countQuery();
        return answerOf(failure, speaker);
    }

private:
    // uses-cert: stamp GOLD 0BA0-AD69-5E88-D2C9
    std::expected<void, api::PortFailure> change(
        const std::optional<api::BtSpeaker>& wanted)
    {
        ++writes;
        if (!failure) {
            speaker = wanted;
        }
        return outcomeOf(failure);
    }

    // uses-cert: stamp GOLD C34A-C13B-8926-B92D
    void countQuery() const { ++reads; }
};

}  // namespace api_test
