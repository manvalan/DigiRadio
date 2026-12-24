// uses-cert: stamp-file GOLD F5F5-4E5B-7F41-1BC0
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
// uses-cert: stamp GOLD 83ED-577D-714D-4256
class ScriptedDsp {
public:
    /// Every command is answered with this outcome.
    // uses-cert: stamp GOLD 6843-EA26-D4CD-73C9
    explicit ScriptedDsp(
        dsp::AudioMailbox& mailbox, Outcome outcome = Outcome())
        : mailbox_(mailbox), outcome_(outcome)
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
    // uses-cert: stamp GOLD ABED-302F-E07F-9447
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
