// uses-cert: stamp-file GOLD 8BAA-6512-FF52-9786
/// @file
/// Periodic service of the BT1058: the UART, the pins and the status around
/// the power sequencer and the module session.
#pragma once

#include <cstdint>

#include "bt1058/bt_analog_view.hpp"
#include "bt1058/bt_line_assembler.hpp"
#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_pins.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "boot/bt_status.hpp"
#include "core/periodic.hpp"
#include "platform/uart_port.hpp"

namespace bt1058 {

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD 88CE-174F-7212-5AF7
struct Bt1058ServiceParts {
    /// The UART of the module.
    platform::IUart& uart;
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
/// byte on the UART and leaves both pins released.
// uses-cert: stamp GOLD 4D34-D04D-EF3D-2132
class Bt1058Service final : public core::IPeriodic {
public:
    /// Works with the given parts.
    explicit Bt1058Service(const Bt1058ServiceParts& parts) noexcept;

    /// Reads the module, moves the power sequence and the session on, writes
    /// at most one line and publishes the status.
    void tick(core::Instant<core::ms> now) override;

    /// Releases both pins and publishes Stopped; the service does nothing
    /// after this.
    void shutDown();

private:
    /// Whether the service still works.
    enum class Run { Active, Stopped };

    void advance(std::uint32_t nowMs);
    void readModule(std::uint32_t nowMs);
    void takeLines(std::uint32_t nowMs);
    void writeNextLine(std::uint32_t nowMs);
    void publish();

    Bt1058ServiceParts parts_;
    BtPowerSequencer sequencer_;
    BtLineAssembler lines_;
    BtModuleSession session_;
    Run run_ = Run::Active;
};

}  // namespace bt1058
