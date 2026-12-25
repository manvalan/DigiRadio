// uses-cert: stamp-file GOLD A37C-191B-BF74-CE28
/// @file
/// A page route: a page compressed with gzip when it is built.
#pragma once

#include <atomic>

#include "boot_shell/esp_http_handler.hpp"
#include "net_shell/tagged_page.hpp"

namespace net_shell {

/// Sends the gzip page of its source, byte for byte, as a chunked answer on
/// the server task, with its ETag and Cache-Control: no-cache; a request
/// whose If-None-Match is that ETag gets 304 and no body. The source is
/// asked once per request, so tag and bytes are of the same page. It reads
/// and changes no state of the board, so it asks no command gate.
// uses-cert: stamp GOLD 6124-2B3C-367E-422E
class StaticPageRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the page of the source, which must outlive the route.
    // uses-cert: stamp GOLD 8CFE-7208-2CEF-CACF
    explicit StaticPageRoute(const ITaggedPageSource& page) noexcept
        : page_(page)
    {
    }

    /// A temporary source would not outlive the route.
    explicit StaticPageRoute(const ITaggedPageSource&&) = delete;

    /// Answers one request.
    void onRequest(boot_shell::IEspHttpExchange& exchange) override;

    /// True once at least one request has been answered whole.
    // uses-cert: stamp GOLD C87F-18DD-C45B-3147
    [[nodiscard]] bool served() const noexcept
    {
        return served_.load(std::memory_order_relaxed);
    }

private:
    [[nodiscard]] bool answerPage(
        boot_shell::IEspHttpExchange& exchange) const;

    const ITaggedPageSource& page_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
};

}  // namespace net_shell
