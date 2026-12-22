// uses-cert: stamp-file GOLD 23C3-4BA0-0FDE-0B01
/// @file
/// Fake output of the sleep and the memory the chosen volume is read from.
#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <vector>

#include "fake_key_value_store.hpp"
#include "sleep_test_constants.hpp"
#include "svc/playback_memory.hpp"
#include "svc/sleep_output.hpp"
#include "svc/source_control.hpp"

namespace svc_test {

/// The commands a sleep can give.
enum class Order : std::uint8_t { Volume, Enter, Leave };

/// One command, with its volume when it sets one.
// uses-cert: stamp GOLD 227E-58A6-0E17-326F
struct Command {
    Order order;
    core::VolumeLevel volume{kSilent};

    /// Same order and volume.
    bool operator==(const Command&) const = default;
};

/// The command that enters standby, and the one that leaves it.
constexpr Command kEnter{Order::Enter};
constexpr Command kLeave{Order::Leave};

/// What was asked of the board and how many of the next calls fail.
// uses-cert: stamp GOLD 1B52-F0E1-1B3B-8F32
struct BoardState {
    std::vector<Command> log;
    std::size_t volumeFailures{0};
    std::size_t enterFailures{0};
    std::size_t leaveFailures{0};
    bool analogOn{true};
};

/// Volume, standby and analog supply in one fake; it records the commands.
// uses-cert: stamp GOLD 3EDD-1C7A-B1B6-27C7
class FakeSleepBoard final : public svc::IVolume,
                             public svc::IStandby,
                             public svc::IAnalogStatus {
public:
    /// The log and the faults, open to the test.
    // uses-cert: stamp GOLD 81D8-C6C9-89ED-955D
    [[nodiscard]] BoardState& state() noexcept { return state_; }

    /// Records the volume.
    // uses-cert: stamp GOLD BCAC-22E4-1CA0-BFF9
    std::expected<void, svc::VolumeError> setVolume(
        core::VolumeLevel volume) override
    {
        state_.log.push_back({Order::Volume, volume});
        if (state_.volumeFailures > 0) {
            --state_.volumeFailures;
            return std::unexpected(svc::VolumeError::Failed);
        }
        return {};
    }

    /// Records the standby.
    // uses-cert: stamp GOLD AFF0-D37A-C2D9-6EEF
    std::expected<void, svc::SourceError> enter() override
    {
        return answer(kEnter, state_.enterFailures);
    }

    /// Records the wake.
    // uses-cert: stamp GOLD 5060-AD78-9C7C-E6E6
    std::expected<void, svc::SourceError> leave() override
    {
        return answer(kLeave, state_.leaveFailures);
    }

    /// What the test set.
    // uses-cert: stamp GOLD 019B-59AF-F2E5-1605
    bool analogOn() const override { return state_.analogOn; }

    /// Always the first one.
    // uses-cert: stamp GOLD AB0B-7DB0-14C6-F05E
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    /// Records the command and fails it while faults are left.
    // uses-cert: stamp GOLD 5D42-BD1F-0E88-6552
    std::expected<void, svc::SourceError> answer(Command command,
                                                 std::size_t& failures)
    {
        state_.log.push_back(command);
        if (failures > 0) {
            --failures;
            return std::unexpected(svc::SourceError::MuteFailed);
        }
        return {};
    }

    BoardState state_;
};

/// The board and a playback memory whose listener chose kQuietChoice.
// uses-cert: stamp GOLD 4B28-D0BA-1A42-6474
struct OutputRig {
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
    FakeSleepBoard board;
    svc::SleepOutput output{board, board, board, memory};

    /// Makes the choice of the listener.
    // uses-cert: stamp GOLD C966-E8F4-F44C-05CB
    OutputRig() { choose(kQuietChoice); }

    /// The listener sets that volume.
    // uses-cert: stamp GOLD EF60-6F09-DB5B-391C
    void choose(core::VolumeLevel volume)
    {
        static_cast<void>(memory.chooseVolume(volume, kStartMs));
    }

    /// The commands given so far, then forgotten.
    // uses-cert: stamp GOLD 2BC3-1E99-5560-BA73
    std::vector<Command> taken()
    {
        return std::exchange(board.state().log, {});
    }
};

}  // namespace svc_test
