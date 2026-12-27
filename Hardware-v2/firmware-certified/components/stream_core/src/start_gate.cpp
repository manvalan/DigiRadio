// uses-cert: stamp-file GOLD FC7E-8342-01A9-4516
/// @file
/// Two thresholds: bytes at once, time for a slow server.

#include "stream/start_gate.hpp"

namespace stream {

// uses-cert: stamp GOLD B242-E2B5-9363-D182
StartGate::StartGate(core::Instant<core::ms> since) noexcept : since_(since) {}

// uses-cert: stamp GOLD E89E-FF4F-0400-FDB7
StartVerdict StartGate::verdict(const RingBytes& fill,
                                core::Instant<core::ms> now) const noexcept
{
    const std::int64_t level = fill.level().value();
    const bool quarter =
        level > 0 && level * kWholePercent >=
                         fill.capacity().value() * kStartFillPercent;
    const bool late = now - since_ >= kStartTimeout &&
                      level >= kStartBlockBytes.value();
    return quarter || late ? StartVerdict::Start : StartVerdict::Wait;
}

}  // namespace stream
