// uses-cert: stamp-file GOLD 5ABE-6F8D-56EF-7A5B
/// @file
/// One round of the USB task.
#include "usb/usb_upkeep.hpp"

#include "usb/cable.hpp"

namespace usb {

// uses-cert: stamp GOLD DB8F-026C-7D3B-0145
UsbUpkeep::UsbUpkeep(const UsbUpkeepParts& parts,
                     const DownloadParts& download) noexcept
    : parts_(parts), download_(download)
{
}

/// The download goes first: the link must not change under it.
// uses-cert: stamp GOLD C59D-0D8B-D248-A039
void UsbUpkeep::tick(core::Instant<core::ms> /*now*/)
{
    if (download_.asked.due()) {
        download_.exit.enter();
        return;
    }
    const auto read = cable();
    if (read.has_value()) {
        parts_.link.follow(*read);
    }
    publish(read.value_or(CableState::Unknown));
}

// uses-cert: stamp GOLD E25B-18ED-9989-0C73
std::optional<CableState> UsbUpkeep::cable() const
{
    const auto report = parts_.power.report();
    if (!report.has_value()) {
        return std::nullopt;
    }
    return cableOf(report->status);
}

// uses-cert: stamp GOLD BE53-7E66-FDA8-4F6A
void UsbUpkeep::publish(CableState cable)
{
    parts_.health.publish({cable, parts_.link.state(), parts_.link.speed(),
                           parts_.chip, parts_.serial.lastDownload()});
}

}  // namespace usb
