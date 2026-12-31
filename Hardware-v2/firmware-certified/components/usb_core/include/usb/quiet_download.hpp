// uses-cert: stamp-file GOLD 36DE-0A16-30DF-325A
/// @file
/// The restart into the ROM download, in its order.
#pragma once

#include "boot/reject_restart.hpp"
#include "usb/i_download_reboot.hpp"
#include "usb/link_keeper.hpp"

namespace usb {

/// What the download is made with. All of it outlives the download.
// uses-cert: stamp GOLD 823A-B0CF-C828-E6D8
struct QuietDownloadParts {
    /// Mute and analog off, as before the other restarts.
    boot::IRestartQuiet& quiet;
    /// The link, which leaves the host before the reset.
    LinkKeeper& link;
    /// The restart into the ROM download itself.
    IDownloadReboot& rom;
};

/// Mutes, powers the analog domain off (condition 1 of the Architetto),
/// takes the link away from the host, then restarts into the ROM download.
// uses-cert: stamp GOLD A6DF-80F4-1911-0FF6
class QuietDownload final : public IDownloadReboot {
public:
    /// Takes the parts without touching them.
    explicit QuietDownload(const QuietDownloadParts& parts) noexcept;

    /// The sequence; the real restart does not return.
    void enter() override;

private:
    QuietDownloadParts parts_;
};

}  // namespace usb
