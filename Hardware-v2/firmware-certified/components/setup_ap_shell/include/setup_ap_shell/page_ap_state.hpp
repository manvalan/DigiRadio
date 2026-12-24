// uses-cert: stamp-file GOLD 2ED6-CF76-7523-5072
/// @file
/// The state of the access point as the pages of the radio see it.
#pragma once

#include "net_shell/switched_page.hpp"
#include "setup_ap/ap_state_cell.hpp"

namespace setup_ap_shell {

/// Gives the page switch the state published by the access point.
// uses-cert: stamp GOLD 473E-7745-F5B8-DF5B
class PageApState final : public net_shell::IAccessPointState {
public:
    /// Reads the cell, which must outlive the adapter.
    // uses-cert: stamp GOLD D837-D25A-827A-7327
    explicit PageApState(const setup_ap::ApStateCell& cell) noexcept
        : cell_(cell)
    {
    }

    /// On only while the access point is really open: a failed opening is
    /// Off. Safe from any task, as the cell is.
    // uses-cert: stamp GOLD 6807-CEFF-A559-B91D
    [[nodiscard]] net_shell::AccessPointState accessPoint()
        const noexcept override
    {
        const bool open = cell_.state() == setup_ap::ApState::On;
        return open ? net_shell::AccessPointState::On
                    : net_shell::AccessPointState::Off;
    }

private:
    const setup_ap::ApStateCell& cell_;
};

}  // namespace setup_ap_shell
