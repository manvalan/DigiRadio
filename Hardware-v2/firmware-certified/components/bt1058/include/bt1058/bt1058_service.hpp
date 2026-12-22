// uses-cert: stamp-file GOLD BE2B-F192-41A6-4F92
/// @file
/// Periodic service of the BT1058: the UART, the pins and the status around
/// the power sequencer and the module session.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/bt_analog_view.hpp"
#include "bt1058/bt_line_assembler.hpp"
#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_pins.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "bt1058/bt_serial_hookup.hpp"
#include "boot/bt_status.hpp"
#include "core/point.hpp"
#include "core/periodic.hpp"
#include "core/power_epoch.hpp"
#include "platform/uart_lines.hpp"
#include "platform/uart_port.hpp"

namespace bt1058 {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD 12A3-FF6B-E3AA-A63C
struct Bt1058ServiceParts {
    /// The UART of the module.
    platform::IUart& uart;
    /// The TX and RX lines of that UART, released when handed over.
    platform::IUartLines& serial;
    /// The control pins of the module.
    IBtPins& pins;
    /// The analog supply, only looked at.
    const IBtAnalogView& analog;
    /// Where the service publishes its state, for the health card.
    boot::BtStatusCell& status;
    /// Where a command asks to open the pairing window.
    BtPairRequestCell& pairRequest;
    /// Where the service publishes the A2DP state and the pairing window.
    BtLinkStateCell& link;
};

/// Driven once per period by its task. With the analog supply off it moves no
/// byte on the UART and leaves its lines and both pins released. It moves
/// bytes only while the lines are connected.
/// A supply cut and raised between two ticks is taken as an Off and then an
/// On in the same tick: lines, reset and session start over.
// uses-cert: stamp GOLD 82A4-DAB9-894E-1F25
class Bt1058Service final : public core::IPeriodic {
public:
    /// Works with the given parts.
    explicit Bt1058Service(const Bt1058ServiceParts& parts) noexcept;

    /// Reads the module, moves the power sequence and the session on, writes
    /// at most one line and publishes the status.
    void tick(core::Instant<core::ms> now) override;

    /// Releases the UART lines and both pins and publishes Stopped; the
    /// service does nothing after this.
    void shutDown();

    /// Connections and releases of the UART lines that failed.
    [[nodiscard]] std::uint32_t lineFailures() const noexcept;

private:
    /// Whether the service still works.
    enum class Run { Active, Stopped };

    void listen(AnalogState analog, core::Instant<core::ms> now);
    void advance(core::Instant<core::ms> now);
    void stepWith(AnalogState analog, core::Instant<core::ms> now);
    void readModule(core::Instant<core::ms> now);
    void takeLines(core::Instant<core::ms> now);
    void writeNextLine(core::Instant<core::ms> now);
    void publish();

    Bt1058ServiceParts parts_;
    BtPowerSequencer sequencer_;
    BtLineAssembler lines_;
    BtModuleSession session_;
    BtSerialHookup serial_;
    Run run_ = Run::Active;
    /// The power-up of the last tick, when that tick saw the supply On.
    std::optional<core::PowerEpoch> seenOn_;
};

}  // namespace bt1058
