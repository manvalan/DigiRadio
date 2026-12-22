// uses-cert: stamp-file GOLD 8BF2-EE2E-D077-10AE
/// @file
/// Read-only port of the analog domain, as the confirmation sees it.
#pragma once

#include <cstdint>

namespace boot {

/// Tells whether the analog domain is on. It switches nothing.
// uses-cert: stamp GOLD 8104-613B-BDE8-BE75
class IAnalogView {
public:
    /// Lets the concrete view release its resources.
    virtual ~IAnalogView() = default;

    /// True while the analog domain may be used.
    [[nodiscard]] virtual bool analogOn() const = 0;

    /// How many times the domain was powered on. Only a change matters.
    [[nodiscard]] virtual std::uint32_t powerCycles() const = 0;
};

/// View of a board whose analog domain is not composed: always off, so that
/// no image can be confirmed until the real view replaces it.
// uses-cert: stamp GOLD 8CE5-9185-01AD-5EC4
class NoAnalogView final : public IAnalogView {
public:
    /// Always false.
    // uses-cert: stamp GOLD 728B-F775-20C0-57AE
    [[nodiscard]] bool analogOn() const override { return false; }

    /// Always zero.
    // uses-cert: stamp GOLD DE94-B186-94C8-18CA
    [[nodiscard]] std::uint32_t powerCycles() const override { return 0; }
};

}  // namespace boot
