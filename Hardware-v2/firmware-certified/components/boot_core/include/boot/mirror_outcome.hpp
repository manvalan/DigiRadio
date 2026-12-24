// uses-cert: stamp-file GOLD C796-F153-9C2A-4AD5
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
    SsidTooLong,    ///< the name is longer than the safe image reads
    KeyIsHex64,     ///< the key is 64 digits, which it would cut
    Unfit,          ///< it could not read it whole for another reason
    OtaInProgress,  ///< an update is being received, nothing is written
    StoreFailed     ///< a write or the read back failed
};

}  // namespace boot
