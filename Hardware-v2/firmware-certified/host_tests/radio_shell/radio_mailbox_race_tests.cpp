// uses-cert: stamp-file GOLD B77C-39A1-6455-4BAB
/// @file
/// Callers that submit and time out while a radio thread executes; run under
/// ThreadSanitizer too.

#include <array>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

#include <gtest/gtest.h>

#include "mailbox_test_constants.hpp"
#include "radio_shell/radio_mailbox.hpp"

namespace {

using std::chrono::milliseconds;
namespace values = radio_shell_test;

/// A binary signal.
// uses-cert: stamp GOLD 7B54-A739-4CD2-5364
class Flag {
public:
    // uses-cert: stamp GOLD 1066-6CAE-636A-513E
    void raise()
    {
        const std::lock_guard lock(mutex_);
        raised_ = true;
        changed_.notify_all();
    }

    // uses-cert: stamp GOLD 357B-EDAB-2DD1-7574
    void wait(core::Delay<core::ms> most)
    {
        std::unique_lock lock(mutex_);
        changed_.wait_for(lock, milliseconds(most.value()),
                          [this] { return raised_; });
        raised_ = false;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool raised_ = false;
};

/// Signals and clock of the build machine.
// uses-cert: stamp GOLD FF78-C28A-47D0-7B27
class ThreadSignals final : public radio_shell::IRadioSignals,
                            public core::IMonotonicClock {
public:
    // uses-cert: stamp GOLD 2360-A76C-0B7D-4F0D
    void raiseWork() override { work_.raise(); }

    // uses-cert: stamp GOLD 0A88-3610-BB21-BDBF
    void waitWork(core::Delay<core::ms> most) override { work_.wait(most); }

    // uses-cert: stamp GOLD 2968-9133-9BE8-4403
    void raiseReply(radio_shell::ReplySlot slot) override
    {
        replies_[static_cast<std::size_t>(slot)].raise();
    }

    // uses-cert: stamp GOLD 4D43-1596-9F91-CCE3
    void waitReply(radio_shell::ReplySlot slot,
                   core::Delay<core::ms> most) override
    {
        replies_[static_cast<std::size_t>(slot)].wait(most);
    }

    // uses-cert: stamp GOLD EA85-751E-0222-EB0F
    [[nodiscard]] core::Instant<core::ms> now() const override
    {
        const auto since = std::chrono::steady_clock::now() - start_;
        return core::Instant<core::ms>{core::fromChrono<core::ms>(
            std::chrono::duration_cast<milliseconds>(since))};
    }

private:
    Flag work_;
    std::array<Flag, radio_shell::kRadioQueueDepth> replies_;
    std::chrono::steady_clock::time_point start_ =
        std::chrono::steady_clock::now();
};

/// The mailbox shared by the threads, and what they counted.
// uses-cert: stamp GOLD ABA8-9EBA-61DB-0229
struct Race {
    ThreadSignals signals;
    radio_shell::RadioMailbox mailbox{signals, signals};
    std::atomic<std::size_t> answered = 0;
    std::atomic<std::size_t> executed = 0;
    std::atomic<bool> done = false;

    /// The radio task: some commands are slow.
    // uses-cert: stamp GOLD C6C0-E288-ED9E-8759
    void serve()
    {
        while (!done) {
            const auto taken = mailbox.take(
                core::Delay<core::ms>{values::kTakeWaitMs});
            if (!taken) {
                continue;
            }
            if (++executed % values::kSlowEvery == 0) {
                std::this_thread::sleep_for(
                    milliseconds(values::kSlowCommandMs));
            }
            mailbox.complete(taken->ticket, {{}, {}});
        }
    }

    /// A caller with this patience.
    // uses-cert: stamp GOLD B856-CB92-0BDA-14AF
    void call(std::uint32_t patienceMs)
    {
        for (std::size_t sent = 0; sent < values::kRequestsEach; ++sent) {
            const auto reply = mailbox.submit(
                radio::command::Refresh{},
                signals.now() + core::Delay<core::ms>{patienceMs});
            answered += reply.has_value() ? 1 : 0;
        }
    }
};

// uses-cert: stamp GOLD 2A73-C9EC-09A7-9D6C
TEST(RadioMailboxRace, EveryAnswerComesFromOneExecution)
{
    Race race;
    std::thread radio([&] { race.serve(); });
    std::array<std::thread, values::kCallers> callers;
    for (std::size_t index = 0; index < callers.size(); ++index) {
        const auto patience = index % 2 == 0 ? values::kShortPatienceMs
                                             : values::kLongPatienceMs;
        callers[index] = std::thread([&, patience] { race.call(patience); });
    }
    for (std::thread& each : callers) {
        each.join();
    }
    race.done = true;
    radio.join();
    EXPECT_GT(race.answered, 0U);
    EXPECT_LE(race.answered, race.executed);
}

}  // namespace
