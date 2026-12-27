// uses-cert: stamp-file GOLD 37F3-EA5B-978E-7E60
/// @file
/// The seam where the trial image wraps the factory source of POWER_UP.
/// The release has no wrap: the boot reads the factory source alone.
#pragma once

#include "radio/power_up_fallback.hpp"
#include "radio/power_up_source.hpp"

namespace radio {

/// What the boot reads POWER_UP from, and whom it asks after a failure.
// uses-cert: stamp GOLD 7873-35FE-9AAD-090C
struct BootSource {
    /// The values of every boot.
    const IPowerUpSource& source;
    /// Asked once when a boot fails; none in the release.
    IPowerUpFallback* fallback = nullptr;
};

/// Puts a source over the factory one; only the trial image has one.
// uses-cert: stamp GOLD 3403-B42B-7441-A478
class IPowerUpWrap {
public:
    /// Lets the concrete wrap release its resources.
    virtual ~IPowerUpWrap() = default;

    /// The source over the factory one, which must outlive the wrap.
    [[nodiscard]] virtual BootSource wrap(
        const IPowerUpSource& factory) noexcept = 0;
};

}  // namespace radio
