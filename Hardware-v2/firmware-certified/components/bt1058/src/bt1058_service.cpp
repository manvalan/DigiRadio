// uses-cert: stamp-file GOLD E1FA-853F-D3EE-0A36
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

/// The instant as the 32-bit millisecond count that the sequencer and the
/// session take. It wraps; they only subtract one count from another.
// uses-cert: stamp GOLD EED7-0D78-C4F5-A512
std::uint32_t wrappingMs(core::Instant<core::ms> now) noexcept
{
    return static_cast<std::uint32_t>(now.fromOrigin().value());
}

}  // namespace

// uses-cert: stamp GOLD 958D-40D1-819E-79D7
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins)
{
}

// uses-cert: stamp GOLD 8EA9-0F81-82BE-86D9
void Bt1058Service::tick(core::Instant<core::ms> now)
{
    if (run_ == Run::Active) {
        advance(wrappingMs(now));
    }
}

// uses-cert: stamp GOLD 2100-38F9-D6E3-5051
void Bt1058Service::advance(std::uint32_t nowMs)
{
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

// uses-cert: stamp GOLD 1893-854D-8F0E-C61E
void Bt1058Service::shutDown()
{
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 4519-8FB3-A64B-838C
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

// uses-cert: stamp GOLD F6BE-24E3-5527-7C66
void Bt1058Service::takeLines(std::uint32_t nowMs)
{
    while (lines_.hasLine()) {
        lines_.next();
        session_.onEvent(parseBtLine(lines_.current()), nowMs);
    }
}

// uses-cert: stamp GOLD 300E-E3C5-C5C5-BCD0
void Bt1058Service::writeNextLine(std::uint32_t nowMs)
{
    const auto outgoing = session_.nextLine(nowMs);
    if (outgoing && wroteLine(parts_.uart, outgoing->line)) {
        session_.markWritten(outgoing->owner, nowMs);
    }
}

}  // namespace bt1058
