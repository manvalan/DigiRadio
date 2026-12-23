// uses-cert: stamp-file GOLD 5D6B-153F-30CE-2B8A
/// @file
/// The state of the copy, from the values of the job to those of the port.

#include "composition/safe_network_status_adapter.hpp"

#include <array>
#include <utility>

namespace composition {

namespace {

using State = api::SafeNetworkState;

/// The state of the port for each value of MirrorOutcome, in its order.
constexpr auto kStates = std::to_array<State>({
    State::NotTried,     // NotSettled
    State::Copied,       // Copied
    State::Copied,       // SameAlready
    State::SsidTooLong,  // SsidTooLong
    State::KeyIsHex64,   // KeyIsHex64
    State::ValueNotCopyable,  // Unfit
    State::NotTried,     // OtaInProgress
    State::StoreFailed,  // StoreFailed
});
static_assert(kStates.size() ==
              std::to_underlying(boot::MirrorOutcome::StoreFailed) + 1U);

}  // namespace

// uses-cert: stamp GOLD 197F-A4E0-8114-2A31
SafeNetworkStatusAdapter::SafeNetworkStatusAdapter(
    const boot::MirrorStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD CD01-D0CB-BBCC-484E
api::SafeNetworkState SafeNetworkStatusAdapter::state() const noexcept
{
    return kStates[std::to_underlying(status_.get())];
}

}  // namespace composition
