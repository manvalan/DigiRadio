// uses-cert: stamp-file GOLD B48B-AF06-EBE7-ABAD
/// @file
/// The callbacks the CDC port of esp_tinyusb calls (private to usb_shell).
#pragma once

#include <atomic>

#include "tinyusb_cdc_acm.h"
#include "usb_shell/cdc_serial.hpp"

namespace usb_shell {

/// The two callbacks of the CDC port and the binding they deliver to.
/// esp_tinyusb calls them from the TinyUSB task with no context, so the
/// binding is one pointer of this class, set once before the install,
/// as IdfSntpApi keeps the listener of its SNTP callback.
// uses-cert: stamp GOLD F3FB-6A72-274B-359E
class CdcCallbacks final {
public:
    /// Makes the binding the one the callbacks deliver to; it must
    /// outlive every later callback.
    static void bind(const CdcBinding& binding) noexcept;

    /// Bytes arrived: they go to the bound session.
    static void onReceive(int itf, cdcacm_event_t* event);

    /// DTR or RTS changed: the lines go to the bound session.
    static void onLines(int itf, cdcacm_event_t* event);

private:
    static std::atomic<const CdcBinding*> bound_;
};

}  // namespace usb_shell
