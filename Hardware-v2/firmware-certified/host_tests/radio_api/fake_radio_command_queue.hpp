// uses-cert: stamp-file GOLD 1B59-34AE-CC72-D094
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

/// Answer to a request of the list.
using Listed = std::expected<std::optional<radio::ServiceList>,
                             radio_api::QueueFailure>;

/// Keeps what it is asked. With no answer scripted a command works and
/// there is no list.
// uses-cert: stamp GOLD 79E9-964F-BFC7-4A60
class FakeRadioCommandQueue final : public radio_api::IRadioCommandQueue {
public:
    // uses-cert: stamp GOLD BB3C-6337-BE85-7F72
    Submitted submit(const radio::RadioCommand& command,
                     std::uint32_t timeoutMs) override
    {
        commands.push_back(command);
        timeouts.push_back(timeoutMs);
        return next(answers, Submitted{radio::CommandStatus{{}, {}}});
    }

    // uses-cert: stamp GOLD 48B2-35EB-FD9D-6BDC
    Listed services(std::uint32_t timeoutMs) override
    {
        timeouts.push_back(timeoutMs);
        return next(lists, Listed{std::nullopt});
    }

    /// Commands submitted, oldest first.
    std::vector<radio::RadioCommand> commands;
    /// Timeout of every request.
    std::vector<std::uint32_t> timeouts;
    /// Answers to the commands still to come.
    std::deque<Submitted> answers;
    /// Answers to the list requests still to come.
    std::deque<Listed> lists;

private:
    template <typename Answer>
    // uses-cert: stamp GOLD A4F6-031E-8325-C4DB
    static Answer next(std::deque<Answer>& scripted, Answer otherwise)
    {
        if (scripted.empty()) {
            return otherwise;
        }
        Answer first = scripted.front();
        scripted.pop_front();
        return first;
    }
};

}  // namespace radio_api_test
