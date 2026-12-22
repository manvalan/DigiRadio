// uses-cert: stamp-file GOLD 6785-5498-3801-4084
/// @file
/// A stand-in for the DSP task that answers every command as told.
#pragma once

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
// uses-cert: stamp GOLD CB56-EAF0-4A50-8801
class ScriptedDsp {
public:
    /// Every command is answered with this outcome.
    // uses-cert: stamp GOLD F27E-6563-DCDC-0ABA
    explicit ScriptedDsp(
        dsp::AudioMailbox& mailbox, Outcome outcome = Outcome())
        : mailbox_(mailbox), outcome_(outcome)
    {
        thread_ = std::jthread(
            [this](const std::stop_token& stop) { serve(stop); });
    }

    /// Stops the thread and gives the commands taken, in order.
    // uses-cert: stamp GOLD CAB6-0FD5-5A61-CA4B
    std::vector<dsp::AudioCommand> commands()
    {
        thread_.request_stop();
        thread_.join();
        return commands_;
    }

private:
    // uses-cert: stamp GOLD 7F78-40D1-7182-9178
    void serve(const std::stop_token& stop)
    {
        while (!stop.stop_requested()) {
            if (const auto next = mailbox_.takeNext()) {
                commands_.push_back(next->command);
                mailbox_.complete(next->ticket, outcome_);
            }
            std::this_thread::yield();
        }
    }

    dsp::AudioMailbox& mailbox_;
    Outcome outcome_;
    std::vector<dsp::AudioCommand> commands_;
    std::jthread thread_;
};

}  // namespace dsp_ports::test
