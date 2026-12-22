// uses-cert: stamp-file GOLD B4AA-0305-80C1-9C8F
/// @file
/// The failures of the radio and of its queue.

#include "radio_api/port_failure_map.hpp"

#include <utility>

#include "radio_api/port_failure_constants.hpp"

namespace radio_api {

// uses-cert: stamp GOLD 870A-5DE1-C365-BBEF
api::PortFailure portFailureOf(radio::RadioError error) noexcept
{
    return kPortFailures[std::to_underlying(error)];
}

// uses-cert: stamp GOLD 5072-8B59-58E7-73A8
api::PortFailure portFailureOf(QueueFailure failure) noexcept
{
    return failure == QueueFailure::Timeout ? api::PortFailure::Timeout
                                            : api::PortFailure::Unavailable;
}

}  // namespace radio_api
