// uses-cert: stamp-file GOLD 00EA-00EB-55D3-FB6F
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

// uses-cert: stamp GOLD 73B0-FE25-F562-73D8
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins)
{
}

// uses-cert: stamp GOLD F177-12B0-A521-0290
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
    // Before the tick of the session: in a phase without a module, the
    // window just asked for is dropped at once.
    parts_.pairRequest.passTo(session_, nowMs);
    session_.tick(nowMs, sequencer_.phase());
    writeNextLine(nowMs);
    publish();
}

// uses-cert: stamp GOLD 8C77-D13E-DCDF-272F
void Bt1058Service::shutDown()
{
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    parts_.link.set(A2dpState::Unknown, BtPairing::Closed);
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 16CB-607A-44B8-0CBF
void Bt1058Service::publish()
{
    parts_.status.set(session_.status(sequencer_.phase()));
    const BtLinkFeatures& features = session_.features();
    parts_.link.set(features.a2dp(), features.isPairingOpen()
                                         ? BtPairing::Open
                                         : BtPairing::Closed);
}

// uses-cert: stamp GOLD 6EB4-FFFD-CE71-323F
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

// uses-cert: stamp GOLD 4601-0788-1984-69C4
void Bt1058Service::takeLines(std::uint32_t nowMs)
{
    while (lines_.hasLine()) {
        lines_.next();
        session_.onEvent(parseBtLine(lines_.current()), nowMs);
    }
}

// uses-cert: stamp GOLD C1AD-2E49-AE9D-8B4B
void Bt1058Service::writeNextLine(std::uint32_t nowMs)
{
    const auto outgoing = session_.nextLine(nowMs);
    if (outgoing && wroteLine(parts_.uart, outgoing->line)) {
        session_.markWritten(outgoing->owner, nowMs);
    }
}

}  // namespace bt1058
