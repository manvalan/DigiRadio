// uses-cert: stamp-file GOLD 5E32-04AC-0AF8-D2E1
/// @file
/// What became of the copy of the network into the safe Wi-Fi namespace.
#pragma once

#include <cstdint>

namespace boot {

/// The closed list of the states of the copy. No value names the network.
enum class MirrorOutcome : std::uint8_t {
    NotSettled,     ///< no link held long enough yet
    Copied,         ///< written and read back
    SameAlready,    ///< the safe namespace held it already
    TooLong,        ///< the safe image could not read it whole
    OtaInProgress,  ///< an update is being received, nothing is written
    StoreFailed     ///< a write or the read back failed
};

}  // namespace boot
