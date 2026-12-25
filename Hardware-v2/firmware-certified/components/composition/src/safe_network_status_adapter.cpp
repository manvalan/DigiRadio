// uses-cert: stamp-file GOLD 9739-88BB-92A0-C3D0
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
    State::NotTried,     // SafeKept
});
static_assert(kStates.size() ==
              std::to_underlying(boot::MirrorOutcome::SafeKept) + 1U);

}  // namespace

// uses-cert: stamp GOLD CA40-083A-94A5-7558
SafeNetworkStatusAdapter::SafeNetworkStatusAdapter(
    const boot::MirrorStatusCell& status) noexcept
    : status_(status)
{
}

// uses-cert: stamp GOLD F75B-4ED1-798B-AE10
api::SafeNetworkState SafeNetworkStatusAdapter::state() const noexcept
{
    return kStates[std::to_underlying(status_.get())];
}

}  // namespace composition
