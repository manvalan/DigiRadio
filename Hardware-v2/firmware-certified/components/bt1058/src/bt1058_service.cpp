// uses-cert: stamp-file GOLD 052F-6986-C2D7-389B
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
#include "boot/shown_text_constants.hpp"

namespace bt1058 {

// The cell keeps no less than what is told to it: a longer text told here
// would be cut a second time, out of sight of this service.
static_assert(kBtVersionTextMax <= boot::kBtShownFirmwareMax);
static_assert(kBtProfileValueMax <= boot::kBtShownProfileMax);

namespace {

/// Whether the whole line went on the UART. A part of it does not count, so
/// that the line is written again.
// uses-cert: stamp GOLD 8453-2F16-639E-72C0
bool wroteLine(platform::IUart& uart, std::string_view line)
{
    const auto* bytes = reinterpret_cast<const std::uint8_t*>(line.data());
    const auto written = uart.write(std::span(bytes, line.size()));
    return written.has_value() && written->value() == line.size();
}

/// Publishes what a line tells of the module: its version, and with it the
/// PROFILE saved earlier, or the PROFILE it holds now.
// uses-cert: stamp GOLD 555C-8CED-FA00-5E22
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
// uses-cert: stamp GOLD 9871-374B-4336-8A53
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

// uses-cert: stamp GOLD BADA-DCE2-33E1-EF07
Bt1058Service::Bt1058Service(const Bt1058ServiceParts& parts) noexcept
    : parts_(parts), sequencer_(parts.pins), serial_(parts.serial)
{
}

// uses-cert: stamp GOLD D63F-9C95-246E-04F9
void Bt1058Service::tick(core::Instant<core::ms> now)
{
    if (run_ == Run::Active) {
        advance(now);
    }
}

// uses-cert: stamp GOLD 7E9E-499A-357E-71D1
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
    publish(now);
}

// uses-cert: stamp GOLD 90C8-44D0-2907-1B9E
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

// uses-cert: stamp GOLD E1D8-FDE2-F750-A2B1
void Bt1058Service::shutDown()
{
    serial_.follow(AnalogState::Off);
    parts_.pins.set(BtPin::Reset, BtPinMode::Float);
    parts_.pins.set(BtPin::SysCtrl, BtPinMode::Float);
    parts_.status.set(boot::BtStatus::Stopped);
    parts_.records.link.set(A2dpState::Unknown, BtPairingState::Closed);
    parts_.status.reportStream({});
    parts_.records.speaker.forget();
    run_ = Run::Stopped;
}

// uses-cert: stamp GOLD 91A7-A9E5-C4CB-1D03
std::uint32_t Bt1058Service::lineFailures() const noexcept
{
    return serial_.failures();
}

// uses-cert: stamp GOLD D91F-6C14-2254-09B6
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

// uses-cert: stamp GOLD 0A92-4F86-CB28-1001
void Bt1058Service::publish(core::Instant<core::ms> now)
{
    parts_.status.set(session_.status(sequencer_.phase()));
    const BtLinkFeatures& features = session_.features();
    parts_.records.link.set(features.tracker().state(),
                            features.pairing().state());
    parts_.status.reportStream(features.tracker().stream());
    parts_.records.speaker.publish(features.tracker().state(), now);
}

// uses-cert: stamp GOLD 87EB-52CB-6477-CADA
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

// uses-cert: stamp GOLD D973-6154-2228-5FD9
void Bt1058Service::takeLines(core::Instant<core::ms> now)
{
    while (lines_.hasLine()) {
        lines_.next();
        const BtEvent event = parseBtLine(lines_.current());
        publishTold(event, parts_);
        parts_.records.speaker.hear(event);
        session_.onEvent(event, now);
    }
}

// uses-cert: stamp GOLD 6FE9-6328-4141-D029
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
