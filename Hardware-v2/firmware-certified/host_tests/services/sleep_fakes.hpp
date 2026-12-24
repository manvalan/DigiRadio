// uses-cert: stamp-file GOLD A1BA-5A41-C6DC-50E0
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
#include "svc/sleep_end.hpp"
#include "svc/sleep_output.hpp"
#include "svc/source_control.hpp"

namespace svc_test {

/// The commands a sleep can give.
enum class Order : std::uint8_t { Volume, Enter, Leave, End };

/// One command, with its volume when it sets one.
// uses-cert: stamp GOLD DF91-0C46-E21F-D82E
struct Command {
    Order order;
    core::VolumeLevel volume{kSilent};

    /// Same order and volume.
    bool operator==(const Command&) const = default;
};

/// The command that enters standby, and the one that leaves it.
constexpr Command kEnter{Order::Enter};
constexpr Command kLeave{Order::Leave};
/// The ordered switch-off asked at the end of the time.
constexpr Command kEnd{Order::End};

/// What was asked of the board and how many of the next calls fail.
// uses-cert: stamp GOLD 5017-C411-DD53-D312
struct BoardState {
    std::vector<Command> log;
    std::size_t volumeFailures{0};
    std::size_t enterFailures{0};
    std::size_t leaveFailures{0};
    bool analogOn{true};
};

/// Volume, standby and analog supply in one fake; it records the commands.
// uses-cert: stamp GOLD AE2F-C5FE-F8F5-09AA
class FakeSleepBoard final : public svc::IVolume,
                             public svc::IStandby,
                             public svc::IAnalogStatus {
public:
    /// The log and the faults, open to the test.
    // uses-cert: stamp GOLD DAAF-27CB-EE91-880B
    [[nodiscard]] BoardState& state() noexcept { return state_; }

    /// Records the volume.
    // uses-cert: stamp GOLD 98F0-A002-B557-1507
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
    // uses-cert: stamp GOLD EEC5-1E83-FC60-29FE
    std::expected<void, svc::SourceError> enter() override
    {
        return answer(kEnter, state_.enterFailures);
    }

    /// Records the wake.
    // uses-cert: stamp GOLD E074-E2A2-646C-1F2D
    std::expected<void, svc::SourceError> leave() override
    {
        return answer(kLeave, state_.leaveFailures);
    }

    /// What the test set.
    // uses-cert: stamp GOLD A394-4FF9-44D7-FC4A
    bool analogOn() const override { return state_.analogOn; }

    /// Always the first one.
    // uses-cert: stamp GOLD F171-15C8-EADA-4E26
    core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }

private:
    /// Records the command and fails it while faults are left.
    // uses-cert: stamp GOLD 10EC-C5A1-EBD5-8D7D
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

/// Records each end of a sleep among the commands of the board.
// uses-cert: stamp GOLD ECB2-C2E1-B3B1-D194
class FakeSleepEnd final : public svc::ISleepEnd {
public:
    /// The board must outlive this.
    // uses-cert: stamp GOLD 8347-D864-8036-8758
    explicit FakeSleepEnd(FakeSleepBoard& board) noexcept : board_{board} {}

    /// Notes the end.
    // uses-cert: stamp GOLD 24D7-2676-DB8B-1BD7
    void sleepEnded(core::Instant<core::ms>) override
    {
        board_.state().log.push_back(kEnd);
    }

private:
    FakeSleepBoard& board_;
};

/// The board and a playback memory whose listener chose kQuietChoice.
// uses-cert: stamp GOLD 6C69-D8B5-A527-D411
struct OutputRig {
    station_test::FakeKeyValueStore store;
    svc::PlaybackMemory memory{store};
    FakeSleepBoard board;
    svc::SleepOutput output{board, board, board, memory};

    /// Makes the choice of the listener.
    // uses-cert: stamp GOLD A896-E7AF-1572-777A
    OutputRig() { choose(kQuietChoice); }

    /// The listener sets that volume.
    // uses-cert: stamp GOLD 3908-F735-C851-1FF2
    void choose(core::VolumeLevel volume)
    {
        static_cast<void>(memory.chooseVolume(volume, kStartMs));
    }

    /// The commands given so far, then forgotten.
    // uses-cert: stamp GOLD CB54-EEA0-EB2F-1891
    std::vector<Command> taken()
    {
        return std::exchange(board.state().log, {});
    }
};

}  // namespace svc_test
