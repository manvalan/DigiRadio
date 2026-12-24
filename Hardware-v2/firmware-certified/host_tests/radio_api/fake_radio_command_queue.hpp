// uses-cert: stamp-file GOLD 5A2B-7628-A109-2F12
/// @file
/// A radio task queue that answers what the test scripted.
#pragma once

#include <deque>
#include <vector>

#include "radio_api/radio_command_queue.hpp"

namespace radio_api_test {

/// Answer to a command.
using Submitted =
    std::expected<radio::CommandStatus, radio_api::QueueFailure>;

/// Keeps what it is asked. With no answer scripted a command works.
// uses-cert: stamp GOLD 872A-99A6-6163-4826
class FakeRadioCommandQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD 261F-9C20-F2B0-B445
    Submitted submit(const radio::RadioCommand& command,
                     core::Instant<core::ms> deadline) override
    {
        commands.push_back(command);
        deadlines.push_back(static_cast<std::uint64_t>(
            deadline.fromOrigin().value()));
        if (answers.empty()) {
            return radio::CommandStatus{{}, {}};
        }
        Submitted first = answers.front();
        answers.pop_front();
        return first;
    }

    /// Commands submitted, oldest first.
    std::vector<radio::RadioCommand> commands;
    /// Deadline of every request.
    std::vector<std::uint64_t> deadlines;
    /// Answers to the commands still to come.
    std::deque<Submitted> answers;
};

}  // namespace radio_api_test
