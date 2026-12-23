// uses-cert: stamp-file GOLD 04EA-E5EB-AB20-5FAC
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
// uses-cert: stamp GOLD 4E14-7234-41B1-1165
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
