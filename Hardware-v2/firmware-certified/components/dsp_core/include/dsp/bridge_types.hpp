// uses-cert: stamp-file GOLD 8096-0819-CBF1-483E
/// @file
/// Named states of the SigmaStudio+ bridge.
#pragma once

#include <cstdint>
#include <optional>

#include "dsp/net_address.hpp"
#include "dsp/program_origin.hpp"

namespace dsp {

/// What an open bridge may write. The command that opens it fixes it.
enum class BridgeScope : std::uint8_t {
    /// Reads, data memory and safeload: no program can be loaded.
    Parameters,
    /// A whole download: registers and program memory too.
    Program,
};

/// Where the bridge stands.
enum class BridgeState : std::uint8_t {
    /// No socket exists.
    Closed,
    /// Open, waiting for its client.
    Listening,
    /// Serving its client.
    Connected,
};

/// Why the bridge closed last.
enum class BridgeCloseReason : std::uint8_t {
    None,
    Command,
    Idle,
    AnalogOff,
    UpdateStarted,
    ListenFailed,
};

/// Why an opening or a connection was refused.
enum class BridgeError : std::uint8_t {
    AnalogOff,
    UpdateRunning,
    NoMemory,
    U14Busy,
    AlreadyOpen,
    Closed,
    WrongPeer,
    Busy,
};

/// State of the analog supply.
enum class AnalogSupply : std::uint8_t { Off, On };

/// Whether a firmware update is being received.
enum class UpdateState : std::uint8_t { Idle, Running };

/// What a person asks for when opening.
// uses-cert: stamp GOLD 2855-D406-CFA0-556D
struct BridgeOpenRequest {
    /// The only client served.
    Ipv4Address peer;
    /// What it may write; the command fixes it.
    BridgeScope scope;
};

/// What decides whether an open bridge may stay open.
// uses-cert: stamp GOLD 882A-E013-2E83-1558
struct BridgeConditions {
    /// The analog supply.
    AnalogSupply supply;
    /// The firmware update.
    UpdateState update;
};

/// The bridge as health and the app see it.
// uses-cert: stamp GOLD 1C66-5A4D-D158-E3A1
struct BridgeStatusView {
    /// Where it stands.
    BridgeState state = BridgeState::Closed;
    /// Scope while open.
    std::optional<BridgeScope> scope{};
    /// Why it closed last.
    BridgeCloseReason closed = BridgeCloseReason::None;
    /// Where the program on the DSP comes from.
    ProgramOrigin program = ProgramOrigin::Firmware;
};

}  // namespace dsp
