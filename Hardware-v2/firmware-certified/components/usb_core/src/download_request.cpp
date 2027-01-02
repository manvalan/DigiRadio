// uses-cert: stamp-file GOLD C997-3036-F4B9-5478
/// @file
/// The gate, then the restart into the ROM download.
#include "usb/download_request.hpp"

namespace usb {

// uses-cert: stamp GOLD 938E-F3CB-9CAE-42A8
DownloadRequest::DownloadRequest(const IDownloadGate& gate,
                                 IDownloadReboot& reboot) noexcept
    : gate_(gate), reboot_(reboot)
{
}

// uses-cert: stamp GOLD C3F6-876A-08E2-3C0C
void DownloadRequest::onCommand(LineCommand command)
{
    answer_ = DownloadOutcome::None;
    if (command == LineCommand::Download) {
        request();
    }
}

// uses-cert: stamp GOLD EE71-AD06-2468-2921
void DownloadRequest::onLineState(LineState lines,
                                  core::Instant<core::ms> at)
{
    answer_ = DownloadOutcome::None;
    signals_.observe(lines, at);
    if (signals_.completed()) {
        request();
    }
}

// uses-cert: stamp GOLD 84C3-44DF-B88F-4491
DownloadOutcome DownloadRequest::answer() const noexcept
{
    return answer_;
}

// uses-cert: stamp GOLD 59F1-B3A3-D8C0-6D88
DownloadOutcome DownloadRequest::last() const noexcept
{
    return last_;
}

// uses-cert: stamp GOLD 43EC-6B8E-F378-4C9B
void DownloadRequest::request()
{
    answer_ = gate_.mayEnter() ? DownloadOutcome::Entered
                               : DownloadOutcome::RefusedBusy;
    last_ = answer_;
    // Both are written before the restart: the real one does not return.
    if (answer_ == DownloadOutcome::Entered) {
        reboot_.enter();
    }
}

}  // namespace usb
