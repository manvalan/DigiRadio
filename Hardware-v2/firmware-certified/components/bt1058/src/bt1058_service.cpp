// uses-cert: stamp-file GOLD A6ED-7F22-57D3-0F4E
/// @file
/// Periodic service of the BT1058.

#include "bt1058/bt1058_service.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

#include "bt1058/bt_event.hpp"
#include "bt1058/bt_session_constants.hpp"

namespace bt1058 {

namespace {

/// Whether the whole line went on the UART. A part of it does not count, so
/// that the line is written again.
// uses-cert: stamp GOLD 70F3-DE60-09FA-226D
bool wroteLine(platform::IUart& uart, std::string_view line)
{
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(line.data());
    const auto written = uart.write(std::span(bytes, line.size()));
    return written.has_value() && *written == line.size();
}

}  // namespace

// uses-cert: stamp GOLD D1F6-3F04-6225-2E3A
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins)
{
}

// uses-cert: stamp GOLD 5167-A6E8-A97D-546A
void Bt1058Service::tick(std::uint32_t nowMs)
{
    if (run_ == Run::Stopped) {
        return;
    }
    const AnalogState analog = parts_.analog.analog(nowMs);
    if (analog == AnalogState::On) {
        readModule(nowMs);
    } else {
        // Half a line of the module that was cut off means nothing.
        lines_ = BtLineAssembler{};
    }
    sequencer_.tick(nowMs, BtSignals{analog, session_.moduleSignal()});
    session_.consumeSignal();
    session_.tick(nowMs, sequencer_.phase());
    writeNextLine(nowMs);
    parts_.status.set(session_.status(sequencer_.phase()));
}

// uses-cert: stamp GOLD 9308-F0F1-BE63-6DB1
void Bt1058Service::shutDown()
{
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 4382-C3B1-7D87-24FB
void Bt1058Service::readModule(std::uint32_t nowMs)
{
    std::array<std::uint8_t, kBtReadChunkBytes> buffer{};
    for (std::size_t chunk = 0; chunk < kBtReadChunksPerTick; ++chunk) {
        const auto received = parts_.uart.read(buffer, 0);
        if (!received) {
            return;
        }
        lines_.feed(std::span(buffer).first(*received));
        takeLines(nowMs);
    }
}

// uses-cert: stamp GOLD BAD9-1B94-8F6C-ED79
void Bt1058Service::takeLines(std::uint32_t nowMs)
{
    while (lines_.hasLine()) {
        lines_.next();
        session_.onEvent(parseBtLine(lines_.current()), nowMs);
    }
}

// uses-cert: stamp GOLD D4BA-1E0F-1E67-E71E
void Bt1058Service::writeNextLine(std::uint32_t nowMs)
{
    const auto outgoing = session_.nextLine(nowMs);
    if (outgoing && wroteLine(parts_.uart, outgoing->line)) {
        session_.markWritten(outgoing->owner, nowMs);
    }
}

}  // namespace bt1058
