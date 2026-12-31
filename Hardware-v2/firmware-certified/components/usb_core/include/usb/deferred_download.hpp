// uses-cert: stamp-file GOLD A65A-808E-6A05-35CF
/// @file
/// The ROM download asked from the TinyUSB task, made by the USB task.
#pragma once

#include <atomic>

#include "usb/i_download_reboot.hpp"

namespace usb {

/// Notes the request of the serial port. The answer goes back first, and
/// the stack cannot be stopped from inside its own task: the USB task
/// makes the download at its next round.
// uses-cert: stamp GOLD D272-0B0E-699F-6325
class DeferredDownload final : public IDownloadReboot {
public:
    /// Notes the request; returns at once.
    void enter() override;

    /// Whether a request waits.
    [[nodiscard]] bool due() const noexcept;

private:
    std::atomic<bool> asked_{false};
};

}  // namespace usb
