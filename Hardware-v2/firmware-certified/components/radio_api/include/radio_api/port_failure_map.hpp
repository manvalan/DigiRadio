// uses-cert: stamp-file GOLD C100-2E61-BA34-38DA
/// @file
/// Failures of the radio and of its queue as the tuner port answers them.
#pragma once

#include "api/port_failure.hpp"
#include "radio/radio_error.hpp"
#include "radio_api/radio_command_queue.hpp"

namespace radio_api {

/// The port failure of a command that the radio could not carry out.
[[nodiscard]] api::PortFailure portFailureOf(radio::RadioError error) noexcept;

/// The port failure of a request that the radio task did not answer.
[[nodiscard]] api::PortFailure portFailureOf(QueueFailure failure) noexcept;

}  // namespace radio_api
