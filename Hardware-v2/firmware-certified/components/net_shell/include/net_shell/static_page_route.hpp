// uses-cert: stamp-file GOLD 90B3-2333-38A9-29E3
/// @file
/// A page route: a page compressed with gzip when it is built.
#pragma once

#include <atomic>

#include "boot_shell/esp_http_handler.hpp"
#include "net_shell/page_source.hpp"

namespace net_shell {

/// Sends the gzip page of its source, byte for byte, as a chunked answer on
/// the server task. It reads and changes no state of the board, so it asks
/// no command gate.
// uses-cert: stamp GOLD 54A8-FA83-D234-8D31
class StaticPageRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the page of the source, which must outlive the route.
    // uses-cert: stamp GOLD 5249-D337-A0EC-0B54
    explicit StaticPageRoute(const IPageSource& page) noexcept
        : page_(page)
    {
    }

    /// A temporary source would not outlive the route.
    explicit StaticPageRoute(const IPageSource&&) = delete;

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

    const IPageSource& page_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
};

}  // namespace net_shell
