// uses-cert: stamp-file GOLD 434E-0AAD-BEF5-158E
/// @file
/// Port that writes the answers of the serial port.
#pragma once

#include <string_view>

namespace usb {

/// Sends one answer line to the host over the serial port (CDC ACM).
// uses-cert: stamp GOLD 46FB-7314-C1FE-79E5
class ISerialOut {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISerialOut() = default;

    /// Queues the line and its end, and sends them; best effort: a host
    /// that does not read loses them.
    virtual void writeLine(std::string_view line) = 0;
};

}  // namespace usb
