// uses-cert: stamp-file GOLD F570-DA83-7CC2-1066
/// @file
/// The AT lines the board sends to the BT1058, one function and no state.
#pragma once

#include <string>
#include <string_view>

#include "bt1058/bt_device_name.hpp"

namespace bt1058 {

/// Commands without arguments. The three Set commands carry the value the
/// board needs, so that no caller can send another one by mistake.
enum class BtAtCommand {
    Ping,
    Version,
    Address,
    NameGet,
    ModeGet,
    ModeSetSource,
    AuxGet,
    AuxSetI2s,
    I2sGet,
    I2sSetSlave48k,
    PairOn,
    PairOff,
    A2dpStatus,
    A2dpDisconnect,
    A2dpAudioOn,
    A2dpAudioOff,
    Reboot,
    ProfileGet,
    ProfileSetSource,
};

/// Whether the module adds the end of its address to the name.
enum class NameSuffix {
    /// The name is shown as it is.
    None,
    /// The module appends the end of its address, so that boards differ.
    Mac,
};

/// The line of a command, with its line end.
[[nodiscard]] std::string_view atLine(BtAtCommand command) noexcept;

/// The line that sets the device name.
[[nodiscard]] std::string nameSetLine(const BtDeviceName& name,
                                      NameSuffix suffix);

}  // namespace bt1058
