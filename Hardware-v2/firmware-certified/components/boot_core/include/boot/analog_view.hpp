// uses-cert: stamp-file GOLD 0E6E-A270-DFB6-1EB8
/// @file
/// Read-only port of the analog domain, as the confirmation sees it.
#pragma once

#include "core/power_epoch.hpp"

namespace boot {

/// Tells whether the analog domain is on. It switches nothing.
// uses-cert: stamp GOLD 8799-2972-87E3-29FD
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
// uses-cert: stamp GOLD 95CD-851F-F830-1B4E
class NoAnalogView final : public IAnalogView {
public:
    /// Always false.
    // uses-cert: stamp GOLD A451-5E9D-1BB5-5DE4
    [[nodiscard]] bool analogOn() const override { return false; }

    /// Always the first epoch.
    // uses-cert: stamp GOLD DAB3-4FB6-FC04-CF63
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return core::PowerEpoch::first();
    }
};

}  // namespace boot
