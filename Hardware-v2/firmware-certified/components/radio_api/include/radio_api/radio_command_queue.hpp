// uses-cert: stamp-file GOLD F20C-0E98-A57E-F311
/// @file
/// Seam through which other tasks reach the radio task.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "radio/dab_service_list.hpp"
#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"

namespace radio_api {

/// Why the radio task gave no answer.
enum class QueueFailure : std::uint8_t {
    /// No answer within the time given.
    Timeout,
    /// The queue had no room for the request.
    Full,
};

/// The queue of the radio task, which alone calls RadioService. Safe to use
/// from any task; every call waits at most timeoutMs for its answer. The
/// shell of the radio task implements it.
// uses-cert: stamp GOLD 4304-6282-08B7-F7A0
class IRadioCommandQueue {
public:
    /// Lets the concrete queue release its resources.
    virtual ~IRadioCommandQueue() = default;

    /// Hands the command to the radio task and waits for how it went.
    [[nodiscard]] virtual std::expected<radio::CommandStatus, QueueFailure>
    submit(const radio::RadioCommand& command, std::uint32_t timeoutMs) = 0;

    /// What RadioService::services() answers on the radio task.
    [[nodiscard]] virtual std::expected<std::optional<radio::ServiceList>,
                                        QueueFailure>
    services(std::uint32_t timeoutMs) = 0;
};

}  // namespace radio_api
