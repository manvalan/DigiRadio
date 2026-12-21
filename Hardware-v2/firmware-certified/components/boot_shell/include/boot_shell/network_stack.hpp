// uses-cert: stamp-file GOLD 1F1D-7F18-8B2D-DF9D
/// @file
/// Network stack of the board, started once.
#pragma once

#include <expected>

#include "boot/boot_error.hpp"
#include "boot/network_stack.hpp"
#include "boot_shell/esp_netif_api.hpp"

namespace boot_shell {

/// Starts the TCP/IP stack and the event loop through the seam. A step that
/// ESP-IDF reports as already done counts as done.
// uses-cert: stamp GOLD 06F0-72E8-EA46-4F66
class NetworkStack final : public boot::INetworkStack {
public:
    /// Works over the given seam, which must outlive the stack.
    explicit NetworkStack(IEspNetifApi& api) noexcept;

    /// Starts the stack; once it has started, later calls ask for nothing.
    [[nodiscard]] std::expected<void, boot::BootError> start() override;

private:
    IEspNetifApi& api_;
    bool started_ = false;
};

}  // namespace boot_shell
