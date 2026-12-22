// uses-cert: stamp-file GOLD 89B5-A730-C684-C421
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
// uses-cert: stamp GOLD 0015-87D9-76FA-8F86
class FakeRadioCommandQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD 0366-FECB-67FE-FD3A
    Submitted submit(const radio::RadioCommand& command,
                     radio::Deadline deadline) override
    {
        commands.push_back(command);
        deadlines.push_back(deadline.atMs);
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
