// uses-cert: stamp-file GOLD 9E98-D302-C41F-8736
/// @file
/// The window of the format of a blank U3, read from the power an update
/// needs and from the state of the running image.
#pragma once

#include "boot/boot_state_query.hpp"
#include "boot/update_power.hpp"
#include "storage/format_window.hpp"

namespace composition {

/// The two sources the window reads. Both outlive it.
// uses-cert: stamp GOLD 4316-1651-2F56-8AF1
struct FormatWindowSources {
    /// TooLow on a low or critical battery, as for an update.
    const boot::IUpdatePower& power;
    /// The state of the running image: only a Valid one is confirmed.
    const boot::IBootStateQuery& image;
};

/// Holds the format on a battery too low for an update and while the
/// running image is not confirmed. A state that cannot be read holds it.
// uses-cert: stamp GOLD 6276-660F-2B78-3BBC
class BootFormatWindow final : public storage::IFormatWindow {
public:
    /// Reads the sources when asked; it changes nothing.
    // uses-cert: stamp GOLD 21BC-64DD-5B72-55A9
    explicit BootFormatWindow(const FormatWindowSources& sources) noexcept
        : sources_{sources}
    {
    }

    /// LowPower first, then ImageOnTrial, else None.
    [[nodiscard]] storage::FormatHold now() const noexcept override;

private:
    FormatWindowSources sources_;
};

}  // namespace composition
