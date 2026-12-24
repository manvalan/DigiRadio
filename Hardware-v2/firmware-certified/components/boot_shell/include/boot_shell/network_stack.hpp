// uses-cert: stamp-file GOLD 3064-E42C-31F1-BF80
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
// uses-cert: stamp GOLD A8FA-CC65-80E0-5E0F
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
