// uses-cert: stamp-file GOLD B0C2-CA7D-4143-D4C2
/// @file
/// States, faults and commands of the access point.
#pragma once

#include <cstdint>

namespace setup_ap {

/// What the access point is doing.
enum class ApState : std::uint8_t {
    /// Closed, nothing wrong.
    Off,
    /// Open to devices.
    On,
    /// The last opening failed.
    Failed
};

/// Why the last opening failed.
enum class ApFault : std::uint8_t {
    /// Nothing failed.
    None,
    /// The board has no usable passphrase: the access point stays closed.
    NoSecret,
    /// The radio driver refused a call.
    Radio
};

/// What the policy asks for.
enum class ApCommand : std::uint8_t {
    /// Leave the access point as it is.
    Keep,
    /// Open it.
    Open,
    /// Close it.
    Close
};

/// Why a port of the access point fails.
enum class ApError : std::uint8_t {
    /// No usable passphrase.
    NoSecret,
    /// The radio driver refused a call.
    Radio
};

/// Whether a firmware update is being received.
enum class UpdateActivity : std::uint8_t {
    /// No update.
    Idle,
    /// An update is being received: the radio is left alone.
    Running
};

}  // namespace setup_ap
