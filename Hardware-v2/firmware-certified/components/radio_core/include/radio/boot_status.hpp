// uses-cert: stamp-file GOLD 6C27-AC5E-FFC6-C943
/// @file
/// The question a tuner asks about the boot, without owning the loader.
#pragma once

#include "radio/band.hpp"
#include "radio/boot_state.hpp"
#include "radio/radio_error.hpp"

namespace radio {

/// Where the boot stands. A read changes nothing.
// uses-cert: stamp GOLD 7A6A-9F46-E2FA-0FC5
class IBootStatus {
public:
    /// Lets the concrete status release its resources.
    virtual ~IBootStatus() = default;

    /// The state at the moment of the read.
    [[nodiscard]] virtual BootState state() const noexcept = 0;
};

/// Ok when the application of the band runs; NotBooted when no application
/// runs, WrongBand when it is the one of the other band. Uses no bus.
[[nodiscard]] RadioStatus requireBooted(const IBootStatus& boot,
                                        Band band) noexcept;

}  // namespace radio
