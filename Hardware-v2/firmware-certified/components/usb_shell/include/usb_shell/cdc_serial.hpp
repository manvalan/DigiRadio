// uses-cert: stamp-file GOLD AF2C-045F-1066-7224
/// @file
/// The serial port (CDC ACM) of esp_tinyusb: its callbacks and its
/// answers.
#pragma once

#include <string_view>

#include "core/monotonic_clock.hpp"
#include "usb/i_serial_out.hpp"
#include "usb/serial_session.hpp"

namespace usb_shell {

/// Where the callbacks of the port deliver: esp_tinyusb calls them with
/// no context, from the TinyUSB task, so the binding lives for the whole
/// run and is set once, at the install.
// uses-cert: stamp GOLD 28C0-1CB2-1A77-1BA4
struct CdcBinding {
    /// The session that reads the lines and DTR and RTS.
    usb::SerialSession& session;
    /// The clock of the instants of DTR and RTS.
    const core::IMonotonicClock& clock;
};

/// Writes the answers on the CDC port of esp_tinyusb, one line each.
// uses-cert: stamp GOLD 86ED-C62D-87BA-7551
class CdcSerialOut final : public usb::ISerialOut {
public:
    /// Queues the line and its end, and flushes without waiting.
    void writeLine(std::string_view line) override;
};

}  // namespace usb_shell
