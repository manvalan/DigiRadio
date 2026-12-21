// uses-cert: stamp-file GOLD 3233-95F9-CC85-C58D
/// @file
/// What one line of the BT1058 says, as a value.
#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace bt1058 {

/// Kinds of line the module sends.
enum class BtEventKind {
    /// The command was accepted.
    Ok,
    /// The command was refused.
    Error,
    /// +VER=..., the version line the module sends at start.
    Banner,
    /// +DEVSTAT=n, the state of the module.
    DeviceStatus,
    /// +A2DPSTAT=n with n from 0 to 5.
    A2dpStatus,
    /// +PAIR=n.
    Pair,
    /// Any other +KEY=text line, such as +MODCFG=1.
    Value,
    /// A line this firmware does not understand.
    Unknown,
};

/// One line of the module, split in its parts. `number` is set for the
/// kinds that carry a number, and is zero otherwise.
// uses-cert: stamp GOLD FF96-ADA9-B2A1-680A
struct BtEvent {
    /// What the line is.
    BtEventKind kind;
    /// Text between the plus and the equals sign; empty for Ok and Error.
    std::string key;
    /// Text after the equals sign.
    std::string text;
    /// Value of the number, for DeviceStatus, A2dpStatus and Pair.
    std::uint32_t number;
};

/// Reads one line, without its line end.
[[nodiscard]] BtEvent parseBtLine(std::string_view line);

}  // namespace bt1058
