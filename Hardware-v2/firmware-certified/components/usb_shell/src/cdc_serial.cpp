// uses-cert: stamp-file GOLD 6FC1-4CFA-A80E-28EE
/// @file
/// The callbacks of the CDC port and its answers.
#include "usb_shell/cdc_serial.hpp"

#include <array>
#include <cstdint>
#include <span>

#include "cdc_callbacks.hpp"
#include "usb_shell/usb_shell_constants.hpp"

namespace usb_shell {

std::atomic<const CdcBinding*> CdcCallbacks::bound_{nullptr};

namespace {

/// Reads what the host sent, a chunk at a time, into the session.
// uses-cert: stamp GOLD 5A61-3E58-296B-C0A1
void readInto(usb::SerialSession& session)
{
    std::array<char, kSerialReadChunkBytes> chunk{};
    std::size_t got = chunk.size();
    while (got == chunk.size()) {
        got = 0;
        if (tinyusb_cdcacm_read(TINYUSB_CDC_ACM_0,
                                reinterpret_cast<std::uint8_t*>(chunk.data()),
                                chunk.size(), &got) != ESP_OK) {
            return;
        }
        session.receive(std::span{chunk.data(), got});
    }
}

}  // namespace

// uses-cert: stamp GOLD 1EFD-424E-2211-0DB6
void CdcCallbacks::bind(const CdcBinding& binding) noexcept
{
    bound_.store(&binding, std::memory_order_release);
}

/// Called by esp_tinyusb from the TinyUSB task when bytes arrived.
// uses-cert: stamp GOLD 401E-3605-6B97-3441
// uses-cert: external-signature[tusb_cdcacm_callback_t] tinyusb
void CdcCallbacks::onReceive(int /*itf*/, cdcacm_event_t* /*event*/)
{
    const CdcBinding* target = bound_.load(std::memory_order_acquire);
    if (target != nullptr) {
        readInto(target->session);
    }
}

/// Called by esp_tinyusb from the TinyUSB task when DTR or RTS changed.
// uses-cert: stamp GOLD 0D32-D6F2-D2E5-E899
// uses-cert: external-signature[tusb_cdcacm_callback_t] tinyusb
void CdcCallbacks::onLines(int /*itf*/, cdcacm_event_t* event)
{
    const CdcBinding* target = bound_.load(std::memory_order_acquire);
    if (target == nullptr || event == nullptr) {
        return;
    }
    const auto& lines = event->line_state_changed_data;
    target->session.lines({lines.dtr, lines.rts}, target->clock.now());
}

// uses-cert: stamp GOLD 4CD6-38C4-3AB5-05E5
void CdcSerialOut::writeLine(std::string_view line)
{
    static_cast<void>(tinyusb_cdcacm_write_queue(
        TINYUSB_CDC_ACM_0, reinterpret_cast<const std::uint8_t*>(line.data()),
        line.size()));
    static_cast<void>(
        tinyusb_cdcacm_write_queue_char(TINYUSB_CDC_ACM_0, kAnswerEnd));
    static_cast<void>(tinyusb_cdcacm_write_flush(TINYUSB_CDC_ACM_0, 0));
}

}  // namespace usb_shell
