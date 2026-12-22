// uses-cert: stamp-file GOLD 1C1F-B047-AC96-8FFE
/// @file
/// GET /api/tuner/slide: the picture of the playing DAB service, in blocks.
#pragma once

#include <array>
#include <atomic>
#include <cstddef>

#include "api/command_gate.hpp"
#include "api/slide_store.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "net_shell/stream_constants.hpp"

namespace net_shell {

/// Sends the slide of the store, byte for byte, as a chunked answer on the
/// server task. It needs no whole copy of the slide. A slide that goes away
/// while it is sent ends the answer short, as the legacy firmware: the app
/// then asks again for the new one.
// uses-cert: stamp GOLD B3A5-DF4A-DCBB-3949
class SlideRoute final : public boot_shell::IEspHttpHandler {
public:
    /// Serves the store, which, with the gate, must outlive the route.
    // uses-cert: stamp GOLD D08A-3C5F-821D-D5A7
    SlideRoute(const api::ISlideStore& slides,
               const api::ICommandGate& gate) noexcept
        : slides_(slides), gate_(gate)
    {
    }

    /// Answers one request.
    void onRequest(boot_shell::IEspHttpExchange& exchange) override;

    /// True once at least one request has been answered whole.
    // uses-cert: stamp GOLD 64E0-CA06-91DC-D9CF
    [[nodiscard]] bool served() const noexcept
    {
        return served_.load(std::memory_order_relaxed);
    }

private:
    /// Count of bytes, as core::Size holds it.
    using Block = core::Size<core::bytes>::Rep;

    void sendSlide(boot_shell::IEspHttpExchange& exchange,
                   const api::SlideInfo& slide);
    [[nodiscard]] bool sendBlocks(boot_shell::IEspHttpExchange& exchange,
                                  const api::SlideInfo& slide, Block first);
    [[nodiscard]] std::expected<Block, api::PortFailure> readAt(
        const api::SlideInfo& slide, Block offset);
    void answerNow(boot_shell::IEspHttpExchange& exchange,
                   const boot::HttpResponse& response);

    const api::ISlideStore& slides_;
    const api::ICommandGate& gate_;
    /// Written by the server task, read by the health and confirm tasks.
    /// Relaxed: the flag publishes no other data.
    std::atomic<bool> served_ = false;
    std::array<std::byte, kSlideChunkBytes.value()> chunk_{};
};

}  // namespace net_shell
