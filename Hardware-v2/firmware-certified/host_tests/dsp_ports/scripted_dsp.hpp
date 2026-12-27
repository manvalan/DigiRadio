// uses-cert: stamp-file GOLD 3193-77AE-1467-A828
/// @file
/// A stand-in for the DSP task that answers every command as told.
#pragma once

#include <chrono>
#include <expected>
#include <functional>
#include <stop_token>
#include <thread>
#include <vector>

#include "dsp/audio_mailbox.hpp"

namespace dsp_ports::test {

/// The outcome of one command.
using Outcome = std::expected<void, dsp::DspError>;

/// Takes and answers the commands of a mailbox in its own thread, until
/// it is asked what it saw.
// uses-cert: stamp GOLD 78DA-8E3C-00D3-2DF6
class ScriptedDsp {
public:
    /// Every command is answered with this outcome, that long after it
    /// was taken. onTaken runs as it is taken, as the state the task
    /// publishes before its answer.
    // uses-cert: stamp GOLD 1A5E-B148-3D62-4032
    explicit ScriptedDsp(dsp::AudioMailbox& mailbox,
        Outcome outcome = Outcome(),
        std::chrono::milliseconds after = std::chrono::milliseconds::zero(),
        std::function<void()> onTaken = [] {})
        : mailbox_(mailbox), outcome_(outcome), after_(after),
          onTaken_(std::move(onTaken))
    {
        thread_ = std::jthread(
            [this](const std::stop_token& stop) { serve(stop); });
    }

    /// Stops the thread and gives the commands taken, in order.
    // uses-cert: stamp GOLD F0D2-D41C-62E8-50F1
    std::vector<dsp::AudioCommand> commands()
    {
        thread_.request_stop();
        thread_.join();
        return commands_;
    }

private:
    // uses-cert: stamp GOLD 8BE7-2DA1-6E65-57FC
    void serve(const std::stop_token& stop)
    {
        while (!stop.stop_requested()) {
            if (const auto next = mailbox_.takeNext()) {
                commands_.push_back(next->command);
                onTaken_();
                std::this_thread::sleep_for(after_);
                mailbox_.complete(next->ticket, outcome_);
            }
            std::this_thread::yield();
        }
    }

    dsp::AudioMailbox& mailbox_;
    Outcome outcome_;
    std::chrono::milliseconds after_;
    std::function<void()> onTaken_;
    std::vector<dsp::AudioCommand> commands_;
    std::jthread thread_;
};

}  // namespace dsp_ports::test
