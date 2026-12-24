// uses-cert: stamp-file GOLD 4FDA-2367-AAB8-0F22
/// @file
/// Table that gives the reset kind of each raw reset cause.

#include "boot/reset_reason.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

namespace boot {

namespace {

/// Reset kind of each raw cause, in the order of RawResetReason.
constexpr auto kKindByRawReason = std::to_array<ResetKind>({
    ResetKind::PowerOn,
    ResetKind::External,
    ResetKind::Software,
    ResetKind::Panic,
    ResetKind::Watchdog,
    ResetKind::Watchdog,
    ResetKind::Watchdog,
    ResetKind::Brownout,
    ResetKind::DeepSleep,
    ResetKind::Other,
});

}  // namespace

// uses-cert: stamp GOLD 3DB8-CCE8-17DC-893B
ResetKind mapResetReason(RawResetReason raw) noexcept
{
    const auto index = static_cast<std::size_t>(std::to_underlying(raw));
    if (index >= kKindByRawReason.size()) {
        return ResetKind::Other;
    }
    return kKindByRawReason[index];
}

}  // namespace boot
