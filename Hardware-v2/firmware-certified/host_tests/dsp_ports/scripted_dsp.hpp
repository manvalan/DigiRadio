// uses-cert: stamp-file GOLD A6AB-86E6-310F-1652
/// @file
/// A stand-in for the DSP task that answers every command as told.
#pragma once

#include <chrono>
#include <expected>
#include <stop_token>
#include <thread>
#include <vector>

#include "dsp/audio_mailbox.hpp"

namespace dsp_ports::test {

/// The outcome of one command.
using Outcome = std::expected<void, dsp::DspError>;

/// Takes and answers the commands of a mailbox in its own thread, until
/// it is asked what it saw.
// uses-cert: stamp GOLD F72A-909B-6DE3-FE82
class ScriptedDsp {
public:
    /// Every command is answered with this outcome, that long after it
    /// was taken.
    // uses-cert: stamp GOLD 30A5-0955-FFE0-C23C
    explicit ScriptedDsp(dsp::AudioMailbox& mailbox,
        Outcome outcome = Outcome(),
        std::chrono::milliseconds after = std::chrono::milliseconds::zero())
        : mailbox_(mailbox), outcome_(outcome), after_(after)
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
    // uses-cert: stamp GOLD C3BC-A176-9393-7537
    void serve(const std::stop_token& stop)
    {
        while (!stop.stop_requested()) {
            if (const auto next = mailbox_.takeNext()) {
                commands_.push_back(next->command);
                std::this_thread::sleep_for(after_);
                mailbox_.complete(next->ticket, outcome_);
            }
            std::this_thread::yield();
        }
    }

    dsp::AudioMailbox& mailbox_;
    Outcome outcome_;
    std::chrono::milliseconds after_;
    std::vector<dsp::AudioCommand> commands_;
    std::jthread thread_;
};

}  // namespace dsp_ports::test
