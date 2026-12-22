// uses-cert: stamp-file GOLD 1DD0-A5D9-3C7B-965E
/// @file
/// Seam through which other tasks reach the radio task.
#pragma once

#include <cstdint>
#include <expected>

#include "radio/radio_command.hpp"
#include "radio/radio_service.hpp"
#include "core/point.hpp"

namespace radio_api {

/// Why the radio task gave no answer.
enum class QueueFailure : std::uint8_t {
    /// No answer by the deadline of the request.
    Timeout,
    /// The queue had no room for the request.
    Full,
};

/// The queue of the radio task, which alone calls RadioService. Safe to use
/// from any task. The shell of the radio task implements it.
// uses-cert: stamp GOLD DC16-6AA6-09C1-6865
class IRadioCommandQueue {
public:
    /// Lets the concrete queue release its resources.
    virtual ~IRadioCommandQueue() = default;

    /// Hands the command to the radio task and waits, at most until the
    /// deadline, for how it went. Full at once when the queue has no room.
    /// A command not started by its deadline is never carried out; one
    /// already running when the deadline passes runs to its end.
    [[nodiscard]] virtual std::expected<radio::CommandStatus, QueueFailure>
    submit(const radio::RadioCommand& command,
           core::Instant<core::ms> deadline) = 0;
};

}  // namespace radio_api
