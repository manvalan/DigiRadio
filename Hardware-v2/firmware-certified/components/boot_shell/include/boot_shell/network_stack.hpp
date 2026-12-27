// uses-cert: stamp-file GOLD A952-8CC8-1890-EFDA
/// @file
/// Network stack of the board, started once.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/network_stack.hpp"
#include "boot_shell/esp_netif_api.hpp"

namespace boot_shell {

/// Starts the event loop and the TCP/IP stack through the seam. A step that
/// ESP-IDF reports as already done counts as done, and each step done is not
/// asked again. The loop does not wait for the netif: the BLE lives on it.
// uses-cert: stamp GOLD 465C-AC17-42C5-89BE
class NetworkStack final : public boot::INetworkStack {
public:
    /// Works over the given seam, which must outlive the stack.
    explicit NetworkStack(IEspNetifApi& api) noexcept;

    /// Asks for the loop and then for the netif, whatever the loop gave; it
    /// succeeds once both are done.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

    /// Whether the event loop was created.
    [[nodiscard]] bool eventLoopReady() const noexcept override;

private:
    IEspNetifApi& api_;
    bool loopReady_ = false;
    bool netifReady_ = false;
};

}  // namespace boot_shell
