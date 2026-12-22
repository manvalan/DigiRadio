// uses-cert: stamp-file GOLD C738-331F-3E1C-AB08
/// @file
/// Periodic service of the BT1058.

#include "bt1058/bt1058_service.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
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

// uses-cert: stamp GOLD A95B-EE79-3BBD-F88D
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins), serial_(parts.serial)
{
}

// uses-cert: stamp GOLD D7CE-400C-E918-CA5E
void Bt1058Service::tick(core::Instant<core::ms> now)
{
    if (run_ == Run::Active) {
        advance(wrappingMs(now));
    }
}

// uses-cert: stamp GOLD 28F4-969F-BBD0-DC00
void Bt1058Service::advance(std::uint32_t nowMs)
{
    // Read before the state: a supply just raised is not yet On.
    const core::PowerEpoch epoch = parts_.analog.powerEpoch();
    const AnalogState analog = parts_.analog.analog(nowMs);
    const bool on = analog == AnalogState::On;
    if (on && seenOn_ && *seenOn_ != epoch) {
        // Cut and raised between two ticks: the Off that nobody saw.
        stepWith(AnalogState::Off, nowMs);
    }
    seenOn_ = on ? std::optional(epoch) : std::nullopt;
    stepWith(analog, nowMs);
    publish();
}

// uses-cert: stamp GOLD 9C5B-F50E-9C00-614E
void Bt1058Service::stepWith(AnalogState analog, std::uint32_t nowMs)
{
    // Before any byte, and before the pins move.
    listen(analog, nowMs);
    sequencer_.tick(nowMs, BtSignals{analog, session_.moduleSignal()});
    session_.consumeSignal();
    // Before the tick of the session: in a phase without a module, the
    // window just asked for is dropped at once.
    parts_.pairRequest.passTo(session_, nowMs);
    session_.tick(nowMs, sequencer_.phase());
    writeNextLine(nowMs);
}

// uses-cert: stamp GOLD BC8B-AF7F-C4E3-C78F
void Bt1058Service::shutDown()
{
    serial_.follow(AnalogState::Off);
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    parts_.link.set(A2dpState::Unknown, BtPairingState::Closed);
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 878D-6E83-D7BE-A5A9
std::uint32_t Bt1058Service::lineFailures() const noexcept
{
    return serial_.failures();
}

// uses-cert: stamp GOLD AFAF-2F05-95C2-2EFB
void Bt1058Service::listen(AnalogState analog, std::uint32_t nowMs)
{
    serial_.follow(analog);
    if (serial_.isConnected()) {
        readModule(nowMs);
    } else {
        // Half a line of the module that was cut off means nothing.
        lines_ = BtLineAssembler{};
    }
}

// uses-cert: stamp GOLD 9141-B996-8118-A3E2
void Bt1058Service::publish()
{
    parts_.status.set(session_.status(sequencer_.phase()));
    const BtLinkFeatures& features = session_.features();
    parts_.link.set(features.a2dp(), features.pairing().state());
}

// uses-cert: stamp GOLD 4EF4-41CE-8229-FBC1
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

// uses-cert: stamp GOLD F7D9-FC46-D16E-789A
void Bt1058Service::takeLines(std::uint32_t nowMs)
{
    while (lines_.hasLine()) {
        lines_.next();
        session_.onEvent(parseBtLine(lines_.current()), nowMs);
    }
}

// uses-cert: stamp GOLD 475C-F851-7F6A-284C
void Bt1058Service::writeNextLine(std::uint32_t nowMs)
{
    const auto outgoing = session_.nextLine(nowMs);
    if (serial_.isConnected() && outgoing &&
        wroteLine(parts_.uart, outgoing->line)) {
        session_.markWritten(outgoing->owner, nowMs);
    }
}

}  // namespace bt1058
