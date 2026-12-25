// uses-cert: stamp-file GOLD 2B73-A387-28E1-3668
/// @file
/// What the button has done, as any task may ask it.
#pragma once

#include <cstdint>

#include "button/button_types.hpp"

namespace button {

/// The last touch and the edges lost.
// uses-cert: stamp GOLD 64D5-EB5E-7A1C-324C
class IButtonReport {
public:
    /// Lets the concrete report release its resources.
    virtual ~IButtonReport() = default;

    /// What the last touch did.
    [[nodiscard]] virtual ToggleOutcome lastOutcome() const noexcept = 0;

    /// Times the ring was full and edges were dropped.
    [[nodiscard]] virtual std::uint32_t overflows() const noexcept = 0;

protected:
    /// Only concrete reports are built; a report is not copied.
    IButtonReport() = default;
    IButtonReport(const IButtonReport&) = delete;
    IButtonReport& operator=(const IButtonReport&) = delete;
};

}  // namespace button
