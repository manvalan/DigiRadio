// uses-cert: stamp-file GOLD 0638-7B71-EEBC-1984
/// @file
/// Read-only port of the analog domain, as the confirmation sees it.
#pragma once

#include "core/power_epoch.hpp"

namespace boot {

/// Tells whether the analog domain is on. It switches nothing.
// uses-cert: stamp GOLD 3607-90D1-9D8E-1562
class IAnalogView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IAnalogView() = default;

    /// True while the analog domain may be used.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// Which power-on of the domain is the current one.
    [[nodiscard]] virtual core::PowerEpoch powerEpoch() const = 0;
};

/// View of a board whose analog domain is not composed: always off, so that
/// no image can be confirmed until the real view replaces it.
// uses-cert: stamp GOLD 5313-6443-D18A-041A
class NoAnalogView final : public IAnalogView {
public:
    /// Always false.
    // uses-cert: stamp GOLD 728B-F775-20C0-57AE
    [[nodiscard]] bool analogOn() const override { return false; }

    /// Always the first epoch.
    // uses-cert: stamp GOLD 531A-4F28-1DCB-009A
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }
};

}  // namespace boot
