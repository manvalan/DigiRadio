// uses-cert: stamp-file GOLD 7D48-CF95-0B27-D30D
/// @file
/// Periodic service of the BT1058: the UART, the pins and the status around
/// the power sequencer and the module session.
#pragma once

#include <cstdint>
#include <optional>

#include "bt1058/bt_analog_view.hpp"
#include "bt1058/bt_dsp_clock_view.hpp"
#include "bt1058/bt_job_board.hpp"
#include "bt1058/bt_line_assembler.hpp"
#include "bt1058/bt_module_session.hpp"
#include "bt1058/bt_pins.hpp"
#include "bt1058/bt_profile_memo.hpp"
#include "bt1058/bt_power_sequencer.hpp"
#include "bt1058/bt_remote_cells.hpp"
#include "bt1058/bt_serial_hookup.hpp"
#include "bt1058/bt_speaker_listening.hpp"
#include "boot/bt_status.hpp"
#include "core/point.hpp"
#include "core/periodic.hpp"
#include "core/power_epoch.hpp"
#include "platform/uart_lines.hpp"
#include "platform/uart_port.hpp"

namespace bt1058 {

/// Where the commands leave their requests for the task of the module.
// uses-cert: stamp GOLD E95B-BA50-C1EA-BBD8
struct BtMailboxes {
    /// The request to open the pairing window.
    BtPairRequestCell& pairRequest;
    /// The orders: searches, connections and the like.
    BtJobBoard& jobs;
};

/// What the service leaves behind for others.
// uses-cert: stamp GOLD 80D4-2BC3-D3E7-B74C
struct BtServiceRecords {
    /// Where the service publishes the A2DP state and the pairing window.
    BtLinkStateCell& link;
    /// Hears the speaker and publishes whether it is listening.
    SpeakerWatch speaker;
    /// Keeps the value of PROFILE before it is written. Without it, or when
    /// it fails, PROFILE is not written.
    IBtProfileMemo* profileMemo = nullptr;
};

/// What the service only looks at, outside the module.
// uses-cert: stamp GOLD 12A1-A341-2F13-7914
struct BtBoardViews {
    /// The analog supply.
    const IBtAnalogView& analog;
    /// The audio clock the DSP gives the module.
    const IBtDspClockView& dsp;
};

/// What the service works with. Every member must outlive the service.
// uses-cert: stamp GOLD DCCA-76DF-7BD2-E587
struct Bt1058ServiceParts {
    /// The UART of the module.
    platform::IUart& uart;
    /// The TX and RX lines of that UART, released when handed over.
    platform::IUartLines& serial;
    /// The control pins of the module.
    IBtPins& pins;
    /// The analog supply and the audio clock of the DSP.
    BtBoardViews views;
    /// Where the service publishes its state, for the health card.
    boot::BtStatusCell& status;
    /// Where the commands leave their requests.
    BtMailboxes mail;
    /// The link cell, the speaker watch and the memo of PROFILE.
    BtServiceRecords records;
};

/// Driven once per period by its task. With the analog supply off it moves no
/// byte on the UART and leaves its lines and both pins released. It moves
/// bytes only while the lines are connected.
/// A supply cut and raised between two ticks is taken as an Off and then an
/// On in the same tick: lines, reset and session start over.
// uses-cert: stamp GOLD C5AA-4699-B541-AA43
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
    void publish(core::Instant<core::ms> now);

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
