// uses-cert: stamp-file GOLD A2B8-7601-58BC-F4BE
/// @file
/// What the button has done, as any task may ask it.
#pragma once

#include <cstdint>

#include "button/button_types.hpp"

namespace button {

/// The last touch and the edges lost.
// uses-cert: stamp GOLD 0AB4-113E-7412-A48D
class IButtonReport {
public:
    /// Lets the concrete report release its resources.
    virtual ~IButtonReport() = default;

    /// What the last touch did.
    [[nodiscard]] virtual ToggleOutcome lastOutcome() const noexcept = 0;

    /// Times the ring was full and edges were dropped.
    [[nodiscard]] virtual std::uint32_t overflows() const noexcept = 0;

    /// Whether touches are read: false until the boot is complete, the
    /// recovery window is over and the interrupt is armed.
    [[nodiscard]] virtual bool armed() const noexcept = 0;

protected:
    /// Only concrete reports are built; a report is not copied.
    IButtonReport() = default;
    IButtonReport(const IButtonReport&) = delete;
    IButtonReport& operator=(const IButtonReport&) = delete;
};

}  // namespace button
