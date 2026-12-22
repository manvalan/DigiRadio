// uses-cert: stamp-file GOLD 1344-C175-307D-680D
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
// uses-cert: stamp GOLD E3AA-6E5E-77A1-B026
class Flag {
public:
    // uses-cert: stamp GOLD 3FFA-2532-F2D1-4FB2
    void raise()
    {
        const std::lock_guard lock(mutex_);
        raised_ = true;
        changed_.notify_all();
    }

    // uses-cert: stamp GOLD 6DEA-1E35-E591-AA95
    void wait(radio::WaitMs most)
    {
        std::unique_lock lock(mutex_);
        changed_.wait_for(lock, milliseconds(most.count),
                          [this] { return raised_; });
        raised_ = false;
    }

private:
    std::mutex mutex_;
    std::condition_variable changed_;
    bool raised_ = false;
};

/// Signals and clock of the build machine.
// uses-cert: stamp GOLD 51E4-ADCC-E287-9D71
class ThreadSignals final : public radio_shell::IRadioSignals,
                            public radio::IClockMs {
public:
    // uses-cert: stamp GOLD 404B-EFE0-35E1-895B
    void raiseWork() override { work_.raise(); }

    // uses-cert: stamp GOLD 5E69-7ECF-6828-5E62
    void waitWork(radio::WaitMs most) override { work_.wait(most); }

    // uses-cert: stamp GOLD 9AF2-421A-4430-826E
    void raiseReply(radio_shell::ReplySlot slot) override
    {
        replies_[static_cast<std::size_t>(slot)].raise();
    }

    // uses-cert: stamp GOLD 3C6F-31AB-F3EE-DA5D
    void waitReply(radio_shell::ReplySlot slot, radio::WaitMs most) override
    {
        replies_[static_cast<std::size_t>(slot)].wait(most);
    }

    // uses-cert: stamp GOLD 6EE5-0A0F-7E59-947C
    [[nodiscard]] std::uint64_t nowMs() const override
    {
        const auto since = std::chrono::steady_clock::now() - start_;
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<milliseconds>(since).count());
    }

private:
    Flag work_;
    std::array<Flag, radio_shell::kRadioQueueDepth> replies_;
    std::chrono::steady_clock::time_point start_ =
        std::chrono::steady_clock::now();
};

/// The mailbox shared by the threads, and what they counted.
// uses-cert: stamp GOLD 2F40-6892-5385-8489
struct Race {
    ThreadSignals signals;
    radio_shell::RadioMailbox mailbox{signals, signals};
    std::atomic<std::size_t> answered = 0;
    std::atomic<std::size_t> executed = 0;
    std::atomic<bool> done = false;

    /// The radio task: some commands are slow.
    // uses-cert: stamp GOLD 3F37-D027-ED1C-2F2E
    void serve()
    {
        while (!done) {
            const auto taken = mailbox.take({values::kTakeWaitMs});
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
    // uses-cert: stamp GOLD F277-A803-F456-C5FB
    void call(std::uint32_t patienceMs)
    {
        for (std::size_t sent = 0; sent < values::kRequestsEach; ++sent) {
            const auto reply = mailbox.submit(
                radio::command::Refresh{}, {signals.nowMs() + patienceMs});
            answered += reply.has_value() ? 1 : 0;
        }
    }
};

// uses-cert: stamp GOLD BFAB-7CBD-AF68-D81D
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
