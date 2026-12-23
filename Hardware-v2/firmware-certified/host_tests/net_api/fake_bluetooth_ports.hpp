// uses-cert: stamp-file GOLD E7F7-B9B9-BEA9-9E8B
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
// uses-cert: stamp GOLD C5A7-F90E-DD6B-185D
inline api::BtSpeaker boseSpeaker()
{
    return {core::MacAddress(kSpeakerMac), *api::BtPeerName::make("Bose")};
}

/// The cached state of the module.
// uses-cert: stamp GOLD 71F7-58CE-8FE3-1BE6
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
    // uses-cert: stamp GOLD 2D87-1B2E-F5AE-2C87
    [[nodiscard]] std::expected<api::BtStatusView, api::PortFailure> status()
        const override
    {
        countQuery();
        return answerOf(failure, view);
    }

    /// The chosen list.
    [[nodiscard]] std::expected<std::vector<api::BtDeviceView>,
                                api::PortFailure>
    // uses-cert: stamp GOLD C4A2-D7AC-BACD-3F31
    paired() const override
    {
        countQuery();
        return answerOf(failure, devices);
    }

    /// The chosen codec.
    // uses-cert: stamp GOLD 791D-9C25-FB95-0877
    [[nodiscard]] std::expected<api::A2dpCodec, api::PortFailure> codec()
        const override
    {
        countQuery();
        return answerOf(failure, negotiated);
    }

private:
    // uses-cert: stamp GOLD 1972-E86D-16EB-E36F
    void countQuery() const { ++reads; }
};

/// The saved speaker.
// uses-cert: stamp GOLD 498D-6EDD-3C5B-035D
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
    // uses-cert: stamp GOLD 1BBF-1EFD-13C5-3AEF
    [[nodiscard]] std::expected<void, api::PortFailure> save(
        const api::BtSpeaker& wanted) override
    {
        return change(wanted);
    }

    /// Forgets the speaker.
    // uses-cert: stamp GOLD 0965-5C45-8434-F8AF
    [[nodiscard]] std::expected<api::BtUnpairing, api::PortFailure> clear()
        override
    {
        return change(std::nullopt).transform(
            [this] { return unpairing; });
    }

    /// The saved speaker.
    [[nodiscard]] std::expected<std::optional<api::BtSpeaker>,
                                api::PortFailure>
    // uses-cert: stamp GOLD 1D00-DA7D-4014-D650
    saved() const override
    {
        countQuery();
        return answerOf(failure, speaker);
    }

private:
    // uses-cert: stamp GOLD 2F33-D9E2-0E98-01EA
    std::expected<void, api::PortFailure> change(
        const std::optional<api::BtSpeaker>& wanted)
    {
        ++writes;
        if (!failure) {
            speaker = wanted;
        }
        return outcomeOf(failure);
    }

    // uses-cert: stamp GOLD 4075-C0A3-4367-03C1
    void countQuery() const { ++reads; }
};

}  // namespace api_test
