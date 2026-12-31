// uses-cert: stamp-file GOLD 6F59-5E06-3776-CC59
/// @file
/// One round of the USB task.
#pragma once

#include <optional>

#include "core/periodic.hpp"
#include "power/power_status_cell.hpp"
#include "usb/deferred_download.hpp"
#include "usb/link_keeper.hpp"
#include "usb/serial_session.hpp"
#include "usb/usb_health.hpp"

namespace usb {

/// What a round reads and writes. All of it outlives the upkeep.
// uses-cert: stamp GOLD 61AC-8187-32E3-D908
struct UsbUpkeepParts {
    /// The last round of the power task: VBUS_GD of the charger.
    const power::PowerStatusCell& power;
    /// The link.
    LinkKeeper& link;
    /// The serial port: the last request of the download.
    const SerialSession& serial;
    /// The section "usb" of the health card.
    UsbHealth& health;
    /// Revision of the chip.
    ChipRevision chip;
};

/// The ROM download: the request noted and the sequence that makes it.
// uses-cert: stamp GOLD 8FA0-56F3-4C4C-36FA
struct DownloadParts {
    /// The request of the serial port.
    const DeferredDownload& asked;
    /// Quiet, link away, restart into the ROM download.
    IDownloadReboot& exit;
};

/// Each round: a download asked is made first; otherwise the link
/// follows the cable of the last power round (nothing before the first)
/// and the health card shows the result.
// uses-cert: stamp GOLD 9E97-116C-F7DD-F2EA
class UsbUpkeep final : public core::IPeriodic {
public:
    /// Takes the parts without touching them.
    UsbUpkeep(const UsbUpkeepParts& parts,
              const DownloadParts& download) noexcept;

    /// One round; the instant is not needed.
    void tick(core::Instant<core::ms> now) override;

private:
    /// The cable of the last power round; nothing before the first.
    [[nodiscard]] std::optional<CableState> cable() const;

    /// Publishes the view of the USB with the cable read.
    void publish(CableState cable);

    UsbUpkeepParts parts_;
    DownloadParts download_;
};

}  // namespace usb
