// uses-cert: stamp-file GOLD C241-3608-24BE-EB29
/// @file
/// The state of the module as the API reads it.
#pragma once

#include <expected>
#include <vector>

#include "api/bluetooth_state.hpp"
#include "boot/bt_status.hpp"
#include "bt1058/bt_job_board.hpp"
#include "bt1058/bt_remote_cells.hpp"

namespace bt_api {

/// Reads published values only: it answers while the module is busy.
// uses-cert: stamp GOLD 63A9-0C1A-977C-8DB8
class BtStateAdapter final : public api::IBluetoothState {
public:
    /// Reads the cells and the board, which outlive the adapter.
    BtStateAdapter(const boot::BtStatusCell& status,
                   const bt1058::BtLinkStateCell& link,
                   const bt1058::BtJobBoard& board) noexcept;

    /// During a connection the A2DP state is "connecting".
    [[nodiscard]] std::expected<api::BtStatusView, api::PortFailure> status()
        const override;

    /// Not offered.
    [[nodiscard]] std::expected<std::vector<api::BtDeviceView>,
                                api::PortFailure>
    paired() const override;

    /// Not offered.
    [[nodiscard]] std::expected<api::A2dpCodec, api::PortFailure> codec()
        const override;

private:
    const boot::BtStatusCell& status_;
    const bt1058::BtLinkStateCell& link_;
    const bt1058::BtJobBoard& board_;
};

}  // namespace bt_api
