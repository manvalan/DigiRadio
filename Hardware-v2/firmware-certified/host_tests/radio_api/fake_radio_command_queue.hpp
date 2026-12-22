// uses-cert: stamp-file GOLD D602-C548-2FE6-7D3B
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
// uses-cert: stamp GOLD EA58-C4FD-4999-F022
class FakeRadioCommandQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD 905D-49F5-1785-9239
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
