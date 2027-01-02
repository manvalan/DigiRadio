// uses-cert: stamp-file GOLD 19E5-BA0E-4D36-DB74
/// @file
/// The "usb" member of the health card.
#pragma once

#include <mutex>
#include <optional>

#include "boot/health_section.hpp"
#include "usb/usb_types.hpp"

namespace usb {

/// Writes cable, link, speed, chip (the revision, "v0.1") and download
/// (the last request of the ROM download: none, entered or busy). Null
/// until the USB side publishes. publish() runs in the task of the USB,
/// renderValue() in the HTTP handler: the view is copied under a lock.
// uses-cert: stamp GOLD 3071-1486-E8AF-CED3
class UsbHealth final : public boot::IHealthSection {
public:
    /// Replaces the view the card shows.
    void publish(const UsbHealthView& view);

    /// The name of the member.
    [[nodiscard]] boot::SectionName name() const override;

    /// The object of the last view.
    [[nodiscard]] std::optional<boot::SectionValue> renderValue()
        const override;

private:
    mutable std::mutex mutex_;
    std::optional<UsbHealthView> view_;
};

}  // namespace usb
