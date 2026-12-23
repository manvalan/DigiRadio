// uses-cert: stamp-file GOLD 1972-3D20-4370-41E6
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
#include "bt1058/bt_settings_constants.hpp"
#include "bt1058/bt_version_constants.hpp"

namespace bt1058 {

namespace {

/// Whether the whole line went on the UART. A part of it does not count, so
/// that the line is written again.
// uses-cert: stamp GOLD 44B6-D932-D4E6-DD8D
bool wroteLine(platform::IUart& uart, std::string_view line)
{
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(line.data());
    const auto written = uart.write(std::span(bytes, line.size()));
    return written.has_value() && written->value() == line.size();
}

/// Publishes what a line tells of the module: its version, and with it the
/// PROFILE saved earlier, or the PROFILE it holds now.
// uses-cert: stamp GOLD 0309-86F5-C9D6-C635
void publishTold(const BtEvent& event, const Bt1058ServiceParts& parts)
{
    const std::string_view text = event.text;
    if (event.kind == BtEventKind::Banner) {
        parts.status.reportFirmware(text.substr(0, kBtVersionTextMax));
        if (parts.records.profileMemo != nullptr) {
            parts.status.reportProfileBefore(
                parts.records.profileMemo->kept());
        }
    } else if (event.kind == BtEventKind::Value &&
               event.key == kKeyProfileSetting) {
        parts.status.reportProfileRead(text.substr(0, kBtProfileValueMax));
    }
}

/// Whether the line may go out: the write of PROFILE only once the value it
/// replaces is saved.
// uses-cert: stamp GOLD 7142-7E2C-9312-03C8
bool isSafeToWrite(std::string_view line, const Bt1058ServiceParts& parts)
{
    if (line != kAtProfileSetSource) {
        return true;
    }
    IBtProfileMemo* const memo = parts.records.profileMemo;
    if (memo == nullptr || !memo->keep(parts.status.profileRead())) {
        return false;
    }
    parts.status.reportProfileBefore(memo->kept());
    return true;
}

}  // namespace

// uses-cert: stamp GOLD F309-57CC-4647-98B7
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins), serial_(parts.serial)
{
}

// uses-cert: stamp GOLD 8004-608E-0058-FEDB
void Bt1058Service::tick(core::Instant<core::ms> now)
{
    if (run_ == Run::Active) {
        advance(now);
    }
}

// uses-cert: stamp GOLD B330-6962-A800-77CD
void Bt1058Service::advance(core::Instant<core::ms> now)
{
    // Read before the state: a supply just raised is not yet On.
    const core::PowerEpoch epoch = parts_.views.analog.powerEpoch();
    const AnalogState analog = parts_.views.analog.analog(now);
    const bool on = analog == AnalogState::On;
    if (on && seenOn_ && *seenOn_ != epoch) {
        // Cut and raised between two ticks: the Off that nobody saw.
        stepWith(AnalogState::Off, now);
    }
    seenOn_ = on ? std::optional(epoch) : std::nullopt;
    stepWith(analog, now);
    publish();
}

// uses-cert: stamp GOLD 4476-8437-FD20-63D9
void Bt1058Service::stepWith(AnalogState analog, core::Instant<core::ms> now)
{
    // Before any byte, and before the pins move.
    listen(analog, now);
    sequencer_.tick(now, BtSignals{analog, session_.moduleSignal()});
    session_.consumeSignal();
    // Before the tick of the session: in a phase without a module, the
    // window just asked for is dropped at once.
    parts_.mail.pairRequest.passTo(session_, now);
    parts_.mail.jobs.exchange(session_.job());
    session_.tick(now, {sequencer_.phase(), parts_.views.dsp.dspClock()});
    writeNextLine(now);
}

// uses-cert: stamp GOLD 8A34-E6B0-40E0-AD11
void Bt1058Service::shutDown()
{
    serial_.follow(AnalogState::Off);
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    parts_.records.link.set(A2dpState::Unknown, BtPairingState::Closed);
    parts_.status.reportStream({});
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 4A43-CD93-C7FF-5F00
std::uint32_t Bt1058Service::lineFailures() const noexcept
{
    return serial_.failures();
}

// uses-cert: stamp GOLD 5995-38BD-E768-0B3A
void Bt1058Service::listen(AnalogState analog, core::Instant<core::ms> now)
{
    serial_.follow(analog);
    if (serial_.isConnected()) {
        readModule(now);
    } else {
        // Half a line of the module that was cut off means nothing.
        lines_ = BtLineAssembler{};
    }
}

// uses-cert: stamp GOLD A490-E176-F690-0847
void Bt1058Service::publish()
{
    parts_.status.set(session_.status(sequencer_.phase()));
    const BtLinkFeatures& features = session_.features();
    parts_.records.link.set(features.tracker().state(),
                            features.pairing().state());
    parts_.status.reportStream(features.tracker().stream());
}

// uses-cert: stamp GOLD E472-FD8B-88A3-C3E2
void Bt1058Service::readModule(core::Instant<core::ms> now)
{
    std::array<std::uint8_t, kBtReadChunkBytes> buffer{};
    for (std::size_t chunk = 0; chunk < kBtReadChunksPerTick; ++chunk) {
        const auto received = parts_.uart.read(
            buffer, platform::RxTimeout::fixed(core::Delay<core::ms>{0}));
        if (!received) {
            return;
        }
        lines_.feed(std::span(buffer).first(received->value()));
        takeLines(now);
    }
}

// uses-cert: stamp GOLD 99B6-FA8A-9A80-A592
void Bt1058Service::takeLines(core::Instant<core::ms> now)
{
    while (lines_.hasLine()) {
        lines_.next();
        const BtEvent event = parseBtLine(lines_.current());
        publishTold(event, parts_);
        session_.onEvent(event, now);
    }
}

// uses-cert: stamp GOLD 027E-5E8A-2B37-D29F
void Bt1058Service::writeNextLine(core::Instant<core::ms> now)
{
    const auto outgoing = session_.nextLine(now);
    if (!serial_.isConnected() || !outgoing) {
        return;
    }
    if (!isSafeToWrite(outgoing->line, parts_)) {
        // Refused here, as the module would refuse it.
        session_.markWritten(*outgoing, now);
        session_.onEvent(BtEvent{BtEventKind::Error, {}, {}, 0}, now);
    } else if (wroteLine(parts_.uart, outgoing->line)) {
        session_.markWritten(*outgoing, now);
    }
}

}  // namespace bt1058
