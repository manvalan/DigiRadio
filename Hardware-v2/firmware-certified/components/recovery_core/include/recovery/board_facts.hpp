// uses-cert: stamp-file GOLD 0DF3-4BF8-C20A-CE69
/// @file
/// What the board says before an installation. Every member starts at the
/// value that refuses, so a fact nobody set never lets the flash be touched.
#pragma once

#include <cstdint>

namespace recovery {

/// Whether the running image was confirmed.
enum class ImageTrust : std::uint8_t { OnTrial, Confirmed };

/// Whether the hour of listening has been closed and confirmed, in this
/// start or in an earlier one.
enum class ListeningHour : std::uint8_t { Open, Closed };

/// Whether an update or an upload is running.
enum class OtaGate : std::uint8_t { Busy, Idle };

/// Whether the analog section is powered.
enum class AnalogSection : std::uint8_t { On, Off };

/// Whether the board may spend power on writing the flash.
enum class PowerSupply : std::uint8_t { LowWithoutInput, Sufficient };

/// Whether the home network is reachable.
enum class NetworkLink : std::uint8_t { Down, Up };

/// Whether the radio is passing to the safe image.
enum class SafeSwitch : std::uint8_t { InProgress, None };

/// The facts of the board at one moment.
// uses-cert: stamp GOLD 6F7E-273E-B0BF-1C88
struct BoardFacts {
    /// The running image.
    ImageTrust running = ImageTrust::OnTrial;
    /// The hour of listening.
    ListeningHour hour = ListeningHour::Open;
    /// The gate of the updates.
    OtaGate ota = OtaGate::Busy;
    /// The analog section.
    AnalogSection analog = AnalogSection::On;
    /// The supply.
    PowerSupply power = PowerSupply::LowWithoutInput;
    /// The network.
    NetworkLink network = NetworkLink::Down;
    /// The passage to the safe image.
    SafeSwitch safeSwitch = SafeSwitch::InProgress;
};

}  // namespace recovery
