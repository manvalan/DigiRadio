// uses-cert: stamp-file GOLD 72DC-05B9-1C79-4F0A
/// @file
/// The question that tells which firmware the BT1058 runs.
#pragma once

#include <string_view>

#include "bt1058/bt_event.hpp"
#include "bt1058/bt_module_firmware.hpp"
#include "bt1058/bt_settings_reconciler.hpp"

namespace bt1058 {

/// Asks AT+VER once and keeps what the module answered: an unknown firmware
/// when it said nothing that names it. No input or output and no time.
// uses-cert: stamp GOLD 8DCB-B30A-D945-4B2F
class BtModuleIdentity {
public:
    /// Asks again, forgetting the last answer.
    void ask() noexcept;

    /// The line of lineToSend() was written.
    void markSent() noexcept;

    /// Takes the +VER line, only while it is awaited.
    void onLine(const BtEvent& event);

    /// The command ended, well or not, or the question is dropped.
    void conclude() noexcept;

    /// Send or AwaitReply while asking, Done otherwise.
    [[nodiscard]] ReconcileAction action() const noexcept;

    /// The line to write when action() is Send, otherwise empty.
    [[nodiscard]] std::string_view lineToSend() const noexcept;

    /// The firmware the module named.
    [[nodiscard]] const ModuleFirmware& firmware() const noexcept;

private:
    ReconcileAction action_ = ReconcileAction::Done;
    ModuleFirmware firmware_ = UnknownFirmware{};
};

}  // namespace bt1058
