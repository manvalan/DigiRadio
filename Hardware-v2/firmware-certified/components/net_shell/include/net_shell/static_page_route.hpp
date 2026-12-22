// uses-cert: stamp-file GOLD 900F-D790-FAA8-7093
/// @file
/// GET /: the page of the board, compressed with gzip when it is built.
#pragma once

#include <atomic>
#include <cstddef>
#include <span>

#include "boot_shell/esp_http_handler.hpp"

namespace net_shell {

/// Sends a gzip page held in memory, byte for byte, as a chunked answer on
/// the server task. It reads and changes no state of the board, so it asks
/// no command gate.
// uses-cert: stamp GOLD 51AA-7448-41E3-ECDB
class StaticPageRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the page, whose bytes must outlive the route.
    // uses-cert: stamp GOLD 0F42-F846-72E3-5E32
    explicit StaticPageRoute(std::span<const std::byte> page) noexcept
        : page_(page)
    {
    }

    /// Answers one request.
    void onRequest(boot_shell::IEspHttpExchange& exchange) override;

    /// True once at least one request has been answered whole.
    // uses-cert: stamp GOLD 3B23-3C49-3937-59B3
    [[nodiscard]] bool served() const noexcept
    {
        return served_.load(std::memory_order_relaxed);
    }

private:
    [[nodiscard]] bool sendPage(boot_shell::IEspHttpExchange& exchange) const;

    std::span<const std::byte> page_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
};

}  // namespace net_shell
