// uses-cert: stamp-file GOLD ECDA-DD49-3F6E-6ADC
/// @file
/// Whether the running image is on trial, from the boot state.
#pragma once

#include "boot/boot_state_query.hpp"
#include "power/ship_ports.hpp"

namespace composition {

/// The trial of the battery shutdown: the running image is on trial while
/// the boot state reads it as waiting for its verification.
// uses-cert: stamp GOLD 18B7-173C-44BB-E1A2
class BootStateTrial final : public power::IImageTrial {
public:
    /// The query must outlive the trial and answer from any task.
    // uses-cert: stamp GOLD FE90-FEA1-1FB1-6FB9
    explicit BootStateTrial(const boot::IBootStateQuery& state) noexcept
        : state_{state}
    {
    }

    /// True while the running image is pending its verification.
    [[nodiscard]] bool onTrial() const override;

private:
    const boot::IBootStateQuery& state_;
};

}  // namespace composition
